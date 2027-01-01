// The controller's vibration. The game drives the DualShock 2's two motors (scePadSetActDirect in
// ps2xRuntime/src/lib/Kernel/Stubs/Pad.cpp): the small one only on or off, the big one with a strength from 0 to 255.
// As in PCSX2: the big motor at the strength the game gives, the small one (only on or off) at full strength.
//
// Where it goes, in this order:
// - the first XInput controller: Xbox controllers, and any controller seen as one (Steam Input, DS4Windows). The big
//   motor to the left (low, heavy) motor, the small one to the right (high, light) one;
// - otherwise a PS4 controller (DualShock 4) with a cable, directly: Sony 054C, 05C4 (first model), 09CC (second),
//   0BA0 (Sony's wireless adapter, seen as a cable). Its output report 0x05, 32 bytes: [1] 0x01 = the motors only (the
//   light stays as it is), [4] the small motor, [5] the big one.
//   Not over Bluetooth: there it needs report 0x11, which switches the controller to its extended input reports, and
//   then DirectInput (GLFW: how the game reads a PS4 controller) no longer sees its buttons until the controller is
//   turned off and on (SDL_hints.h, SDL_HINT_JOYSTICK_HIDAPI_PS4_RUMBLE). With Bluetooth: Steam or DS4Windows.
//
// The writes go through a thread of their own: a USB write can take a few milliseconds, and the game asks up to once a
// frame. SOR_VIBRATION=0 (launcher: CONTROLS > VIBRATION OFF) turns it all off. The motors stop when the game stops
// asking for a quarter of a second (a pause, a load), when the window loses the focus or is hidden (tests), and when
// the game closes.

#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>

namespace
{
    using Clock = std::chrono::steady_clock;

    struct Vibration
    {
        WORD left;  // low-frequency motor
        WORD right; // high-frequency motor
    };
    struct GamepadState
    {
        DWORD packet;
        WORD buttons;
        BYTE lt, rt;
        SHORT lx, ly, rx, ry;
    };
    using SetStateFn = DWORD(WINAPI *)(DWORD, Vibration *);
    using GetStateFn = DWORD(WINAPI *)(DWORD, GamepadState *);

    // Shared by the game, the window loop and the writer. On the heap and never freed: the writer thread may still be
    // waiting when the process ends, and a condition variable destroyed under a waiting thread is undefined.
    struct Shared
    {
        std::mutex lock;
        std::condition_variable wake; // the writer waits for a change
        std::condition_variable sent; // the exit waits for the motors to be stopped
        bool loaded = false, off = false, writer = false, focused = true;
        WORD wantLeft = 0, wantRight = 0; // what the game asks now (0 when stopped)
        WORD sentLeft = 0, sentRight = 0; // what the writer last sent
        Clock::time_point lastAsk{};
        int asked = 0;
        unsigned lastPair = 0;
    };
    Shared &S()
    {
        static Shared *s = new Shared;
        return *s;
    }

    void say(const char *fmt, ...)
    {
        std::va_list ap;
        va_start(ap, fmt);
        std::fputs("[sor] vibration: ", stdout);
        std::vprintf(fmt, ap);
        std::fputs("\n", stdout);
        va_end(ap);
        std::fflush(stdout);
    }

    // ---- the writer thread's own ----
    SetStateFn s_set = nullptr;
    GetStateFn s_get = nullptr;
    int s_pad = -1; // XInput slot in use
    HANDLE s_ds4 = INVALID_HANDLE_VALUE;
    USHORT s_ds4Len = 0;
    bool s_btTold = false;
    int s_logged = 0;
    // hid.dll and setupapi.dll: loaded, not linked
    decltype(&HidD_GetHidGuid) s_hidGuid = nullptr;
    decltype(&HidD_GetAttributes) s_hidAttr = nullptr;
    decltype(&HidD_GetPreparsedData) s_hidPrep = nullptr;
    decltype(&HidD_FreePreparsedData) s_hidFree = nullptr;
    decltype(&HidP_GetCaps) s_hidCaps = nullptr;
    decltype(&SetupDiGetClassDevsW) s_diGet = nullptr;
    decltype(&SetupDiEnumDeviceInterfaces) s_diEnum = nullptr;
    decltype(&SetupDiGetDeviceInterfaceDetailW) s_diDetail = nullptr;
    decltype(&SetupDiDestroyDeviceInfoList) s_diFree = nullptr;

    template <typename F>
    void load(F &f, HMODULE dll, const char *name)
    {
        f = dll ? reinterpret_cast<F>(reinterpret_cast<void *>(GetProcAddress(dll, name))) : nullptr;
    }

    void loadDlls()
    {
        HMODULE x = LoadLibraryW(L"xinput1_4.dll");
        if (!x)
            x = LoadLibraryW(L"xinput9_1_0.dll");
        load(s_set, x, "XInputSetState");
        load(s_get, x, "XInputGetState");
        HMODULE h = LoadLibraryW(L"hid.dll");
        HMODULE d = LoadLibraryW(L"setupapi.dll");
        load(s_hidGuid, h, "HidD_GetHidGuid");
        load(s_hidAttr, h, "HidD_GetAttributes");
        load(s_hidPrep, h, "HidD_GetPreparsedData");
        load(s_hidFree, h, "HidD_FreePreparsedData");
        load(s_hidCaps, h, "HidP_GetCaps");
        load(s_diGet, d, "SetupDiGetClassDevsW");
        load(s_diEnum, d, "SetupDiEnumDeviceInterfaces");
        load(s_diDetail, d, "SetupDiGetDeviceInterfaceDetailW");
        load(s_diFree, d, "SetupDiDestroyDeviceInfoList");
    }

    // A PS4 controller with a cable (see the top): its HID interface, open for writing. Only Sony devices are opened.
    void findDs4()
    {
        if (!s_hidGuid || !s_hidAttr || !s_hidPrep || !s_hidFree || !s_hidCaps || !s_diGet || !s_diEnum || !s_diDetail ||
            !s_diFree)
            return;
        GUID guid;
        s_hidGuid(&guid);
        HDEVINFO set = s_diGet(&guid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (set == INVALID_HANDLE_VALUE)
            return;
        SP_DEVICE_INTERFACE_DATA ifd{};
        ifd.cbSize = sizeof(ifd);
        for (DWORD i = 0; s_ds4 == INVALID_HANDLE_VALUE && s_diEnum(set, nullptr, &guid, i, &ifd); ++i)
        {
            DWORD need = 0;
            s_diDetail(set, &ifd, nullptr, 0, &need, nullptr);
            if (need < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))
                continue;
            std::vector<unsigned char> buf(need);
            auto *det = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W *>(buf.data());
            det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
            if (!s_diDetail(set, &ifd, det, need, nullptr, nullptr))
                continue;
            std::wstring path(det->DevicePath);
            for (wchar_t &c : path)
                c = static_cast<wchar_t>(std::towlower(c));
            if (path.find(L"054c") == std::wstring::npos)
                continue;
            HANDLE h = CreateFileW(det->DevicePath, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                   OPEN_EXISTING, 0, nullptr);
            if (h == INVALID_HANDLE_VALUE)
                continue;
            HIDD_ATTRIBUTES a{};
            a.Size = sizeof(a);
            HIDP_CAPS caps{};
            PHIDP_PREPARSED_DATA pp = nullptr;
            const bool ds4 = s_hidAttr(h, &a) && a.VendorID == 0x054C &&
                             (a.ProductID == 0x05C4 || a.ProductID == 0x09CC || a.ProductID == 0x0BA0);
            if (ds4 && s_hidPrep(h, &pp))
            {
                s_hidCaps(pp, &caps);
                s_hidFree(pp);
            }
            if (ds4 && caps.InputReportByteLength == 64 && caps.OutputReportByteLength >= 32) // 64: USB, 547: Bluetooth
            {
                s_ds4 = h;
                s_ds4Len = caps.OutputReportByteLength;
                say("PS4 controller with a cable found (054c:%04x)", a.ProductID);
                break;
            }
            if (ds4 && !s_btTold)
            {
                s_btTold = true;
                say("PS4 controller over Bluetooth: no vibration from the game (Steam or DS4Windows can give it)");
            }
            CloseHandle(h);
        }
        s_diFree(set);
    }

    void closeDs4()
    {
        if (s_ds4 != INVALID_HANDLE_VALUE)
            CloseHandle(s_ds4);
        s_ds4 = INVALID_HANDLE_VALUE;
    }

    bool writeDs4(WORD left, WORD right)
    {
        std::vector<unsigned char> r(s_ds4Len, 0);
        r[0] = 0x05;
        r[1] = 0x01;                                   // the motors only: the light stays as it is
        r[4] = static_cast<unsigned char>(right >> 8); // the small motor (high, light)
        r[5] = static_cast<unsigned char>(left >> 8);  // the big one (low, heavy)
        DWORD n = 0;
        return WriteFile(s_ds4, r.data(), static_cast<DWORD>(r.size()), &n, nullptr) && n == r.size();
    }

    // XInput first (an Xbox controller, or Steam / DS4Windows), then a PS4 controller with a cable.
    void findTarget()
    {
        if (s_get)
            for (DWORD i = 0; i < 4 && s_pad < 0; ++i)
            {
                GamepadState st{};
                if (s_get(i, &st) == ERROR_SUCCESS)
                    s_pad = static_cast<int>(i);
            }
        if (s_pad < 0 && s_ds4 == INVALID_HANDLE_VALUE)
            findDs4();
    }

    void writer()
    {
        loadDlls();
        findTarget();
        if (s_ds4 != INVALID_HANDLE_VALUE) // a first write with the motors still: the way to the controller works
        {
            const bool ok = writeDs4(0, 0);
            say("PS4 controller, first write with the motors off: %s", ok ? "ok" : "FAILED");
            if (!ok)
                closeDs4();
        }
        say("on (%s)", s_pad >= 0 ? "XInput controller" : s_ds4 != INVALID_HANDLE_VALUE ? "PS4 controller with a cable"
                                   : !s_set && !s_hidGuid                       ? "XInput and HID not found"
                                                                                : "no controller yet");
        Clock::time_point lastScan = Clock::now();
        Shared &s = S();
        std::unique_lock<std::mutex> lk(s.lock);
        WORD sentL = 0, sentR = 0;
        for (;;)
        {
            s.wake.wait(lk, [&] { return s.wantLeft != sentL || s.wantRight != sentR; });
            const WORD l = s.wantLeft, r = s.wantRight;
            lk.unlock();
            if (s_pad < 0 && s_ds4 == INVALID_HANDLE_VALUE && Clock::now() - lastScan > std::chrono::seconds(1))
            {
                lastScan = Clock::now(); // plugged in later: looked for again at most once a second
                findTarget();
            }
            const char *to = "no controller";
            if (s_pad >= 0)
            {
                Vibration v{l, r};
                if (s_set(static_cast<DWORD>(s_pad), &v) == ERROR_SUCCESS)
                    to = "XInput";
                else
                {
                    s_pad = -1;
                    to = "the XInput controller is gone";
                }
            }
            else if (s_ds4 != INVALID_HANDLE_VALUE)
            {
                if (writeDs4(l, r))
                    to = "PS4 controller";
                else
                {
                    closeDs4();
                    to = "the PS4 controller is gone";
                }
            }
            if (s_logged < 40) // tests: the first changes are enough
            {
                ++s_logged;
                say("left %u right %u (%s)", l, r, to);
            }
            lk.lock();
            sentL = l;
            sentR = r;
            s.sentLeft = l;
            s.sentRight = r;
            s.sent.notify_all();
        }
    }

    // Under the lock: a new value for the motors, for the writer.
    void want(Shared &s, WORD left, WORD right)
    {
        if (left == s.wantLeft && right == s.wantRight)
            return;
        s.wantLeft = left;
        s.wantRight = right;
        s.wake.notify_one();
    }

    void stopAtExit()
    {
        Shared &s = S();
        std::unique_lock<std::mutex> lk(s.lock);
        want(s, 0, 0);
        s.sent.wait_for(lk, std::chrono::milliseconds(300), [&] { return !s.sentLeft && !s.sentRight; });
    }
}

// From the game (Pad.cpp), whenever it sets the motors: small on/off, big 0-255.
void sorVibra(int port, bool small, uint8_t big)
{
    if (port != 0)
        return;
    Shared &s = S();
    std::lock_guard<std::mutex> lk(s.lock);
    if (!s.loaded)
    {
        s.loaded = true;
        if (const char *v = std::getenv("SOR_VIBRATION"); v && v[0] == '0')
        {
            s.off = true;
            say("off (SOR_VIBRATION=0)");
        }
        else
        {
            std::thread(writer).detach();
            s.writer = true;
            std::atexit(stopAtExit);
        }
    }
    if (s.off)
        return;
    s.lastAsk = Clock::now();
    const unsigned pair = (small ? 0x100u : 0u) | big;
    if (pair != s.lastPair && s.asked < 40) // tests: what the game asks, even with the window hidden
    {
        ++s.asked;
        say("the game asks small %s big %u%s", small ? "on" : "off", big,
            s.focused ? "" : " (window not in focus: nothing sent)");
    }
    s.lastPair = pair;
    if (s.focused)
        want(s, static_cast<WORD>(big * 257u), small ? 65535 : 0);
}

// From the window loop (ps2_runtime.cpp), once per window frame.
void sorVibraTurno(bool focused)
{
    Shared &s = S();
    std::lock_guard<std::mutex> lk(s.lock);
    s.focused = focused;
    if (!s.writer || (!s.wantLeft && !s.wantRight))
        return;
    if (!focused || Clock::now() - s.lastAsk > std::chrono::milliseconds(250))
        want(s, 0, 0);
}
