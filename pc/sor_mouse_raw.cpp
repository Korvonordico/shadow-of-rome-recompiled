// Shadow of Rome PC port - the mouse movement read the moment Windows has it, on a thread of its own.
//
// Why (29/12/2026, the author: «a volte aveva tipo dei micro scatti la visuale e poi col tempo si aggiustava»): the window
// loop reads the mouse 60 times a second and the game takes what is there 60 times a second, on two clocks that drift.
// When the two moments come close, one game frame finds nothing and the next finds twice as much, for a while, until they
// drift apart again. Here every movement is added up as it arrives, so each game frame takes just what the hand did since
// the frame before.
//
// How: a hidden message window with raw input (the same source GLFW uses for the taken pointer, so the same counts and the
// same speed). Windows sends a kind of raw device to ONE window per program: registering ours takes it from GLFW, whose own
// movement then stays at zero; when GLFW registers again (focus, full screen) pc/sor_mouse.cpp sees its movement come back,
// counts that and calls sorRawMouseStart again.
//
// Kept apart from sor_mouse.cpp because it needs windows.h, whose names clash with raylib's.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <atomic>
#include <cstdio>
#include <thread>
#include <mutex>
#include <system_error>

namespace
{
    std::atomic<HWND> g_window{nullptr};
    std::mutex guard;
    bool active = false, absolute = false, virtualScreen = false;
    HANDLE device = nullptr;
    long px = 0, py = 0;
    long long totalX = 0, totalY = 0;
    HANDLE g_ready = nullptr;

    void accumulate(const RAWINPUT &r)
    {
        std::lock_guard<std::mutex> lock(guard);
        if (!active) return;
        const RAWMOUSE &q = r.data.mouse;
        if (!(q.usFlags & MOUSE_MOVE_ABSOLUTE))
        {
            totalX += q.lLastX;
            totalY += q.lLastY;
            return;
        }
        const bool all = (q.usFlags & MOUSE_VIRTUAL_DESKTOP) != 0;
        const long x = MulDiv(q.lLastX, GetSystemMetrics(all ? SM_CXVIRTUALSCREEN : SM_CXSCREEN), 65535);
        const long y = MulDiv(q.lLastY, GetSystemMetrics(all ? SM_CYVIRTUALSCREEN : SM_CYSCREEN), 65535);
        if (absolute && device == r.header.hDevice && all == virtualScreen)
        {
            totalX += x - px;
            totalY += y - py;
        }
        absolute = true;
        virtualScreen = all;
        device = r.header.hDevice;
        px = x;
        py = y;
    }

    LRESULT CALLBACK turn(HWND w, UINT m, WPARAM wp, LPARAM lp)
    {
        if (m == WM_INPUT)
        {
            RAWINPUT r{};
            UINT size = sizeof(r);
            if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lp), RID_INPUT, &r, &size, sizeof(RAWINPUTHEADER)) != static_cast<UINT>(-1) &&
                r.header.dwType == RIM_TYPEMOUSE)
                accumulate(r);
        }
        return DefWindowProcW(w, m, wp, lp); // WM_INPUT needs it too: it frees the message's data
    }

    void loop()
    {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
        WNDCLASSW c{};
        c.lpfnWndProc = turn;
        c.hInstance = GetModuleHandleW(nullptr);
        c.lpszClassName = L"SorRawMouse";
        RegisterClassW(&c);
        g_window.store(CreateWindowExW(0, c.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, c.hInstance, nullptr));
        SetEvent(g_ready);
        MSG m;
        while (g_window.load() && GetMessageW(&m, nullptr, 0, 0) > 0)
            DispatchMessageW(&m);
        if (HWND w = g_window.exchange(nullptr)) DestroyWindow(w);
    }

    struct Reader
    {
        std::thread worker;
        ~Reader()
        {
            if (worker.joinable())
            {
                WaitForSingleObject(g_ready, INFINITE);
                if (HWND w = g_window.load()) PostMessageW(w, WM_QUIT, 0, 0);
                worker.join();
            }
            if (g_ready) CloseHandle(g_ready);
        }
    };
}

// Main thread: distinguish a GLFW takeover from a second report of our own movement.
bool sorRawMouseOwnsInput()
{
    RAWINPUTDEVICE devices[16];
    UINT count = 16;
    const UINT n = GetRegisteredRawInputDevices(devices, &count, sizeof(devices[0]));
    if (n > 16) return false;
    for (UINT i = 0; i < n; ++i)
        if (devices[i].usUsagePage == 1 && devices[i].usUsage == 2)
            return devices[i].hwndTarget && devices[i].hwndTarget == g_window.load();
    return false;
}

bool sorRawMouseStart()
{
    static Reader reader;
    if (!g_ready)
    {
        g_ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!g_ready) return false;
        try { reader.worker = std::thread(loop); }
        catch (const std::system_error &) { CloseHandle(g_ready); g_ready = nullptr; return false; }
    }
    if (WaitForSingleObject(g_ready, 2000) != WAIT_OBJECT_0) return false;
    std::lock_guard<std::mutex> lock(guard);
    absolute = false;
    const HWND w = g_window.load();
    RAWINPUTDEVICE d{0x01, 0x02, RIDEV_INPUTSINK, w}; // the mouse; sink: a message window never has the focus
    const bool ok = w && RegisterRawInputDevices(&d, 1, sizeof(d));
    if (!ok)
    {
        std::printf("[sor] mouse: raw input refused (error %lu), read once per turn of the window\n", GetLastError());
        std::fflush(stdout);
    }
    active = ok;
    return ok;
}

void sorRawMouseStop()
{
    if (g_window.load() && sorRawMouseOwnsInput())
    {
        RAWINPUTDEVICE d{1, 2, RIDEV_REMOVE, nullptr};
        RegisterRawInputDevices(&d, 1, sizeof(d));
    }
    std::lock_guard<std::mutex> lock(guard);
    active = absolute = false;
    totalX = totalY = 0;
}

void sorRawMouseTake(float &x, float &y)
{
    std::lock_guard<std::mutex> lock(guard);
    x = static_cast<float>(totalX);
    y = static_cast<float>(totalY);
    totalX = totalY = 0;
}
