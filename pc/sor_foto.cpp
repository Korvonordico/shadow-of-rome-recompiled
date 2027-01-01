// The photo key: F12 saves a picture of the game in the "photos" folder next to sor.exe, named with the date and
// time ("Shadow of Rome 2026-11-19 15-40-12.png"). A short click sound says it was taken.
//
// With the video card drawing the window (the normal case), PCSX2's GS saves the picture itself at the resolution
// it draws at (4x = about 2560 high), not the window's: sharp, without the launcher's ReShade. Without it (the
// processor draws), raylib copies the window.
//
// F12 is the engine panel only with SOR_DEBUG_PANEL=1 (launcher, DEBUG): then the photo key is off. raylib's own
// F12 (screenshot000.png in the game folder, black with the video card) is off at build time (pc/CMakeLists.txt).

#include "raylib.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <string>
#include <system_error>

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>
#include <mmsystem.h>

bool sorGpuPhoto(const char *path); // gs/gs_pcsx2_mirror.cpp

std::atomic<bool> g_sorScattoChiesto{false}; // tests: the remote's "scatto" (pc/sor_prove.cpp), read by the window loop

namespace
{
    std::filesystem::path photoDir()
    {
        wchar_t exe[MAX_PATH * 4] = {};
        const DWORD n = GetModuleFileNameW(nullptr, exe, static_cast<DWORD>(sizeof(exe) / sizeof(exe[0])));
        std::filesystem::path dir = (n > 0) ? std::filesystem::path(exe).parent_path() : std::filesystem::current_path();
        return dir / "photos";
    }

    std::string stamp()
    {
        const std::time_t now = std::time(nullptr);
        std::tm tm{};
        localtime_s(&tm, &now);
        char b[32];
        std::strftime(b, sizeof(b), "%Y-%m-%d %H-%M-%S", &tm);
        return b;
    }
}

void sorFotoTasto()
{
    std::error_code ec;
    const std::filesystem::path dir = photoDir();
    std::filesystem::create_directories(dir, ec);
    if (ec)
    {
        std::printf("[sor] photo: cannot make %s (%s)\n", reinterpret_cast<const char *>(dir.u8string().c_str()), ec.message().c_str());
        std::fflush(stdout);
        return;
    }
    // Two photos in the same second: " 2", " 3"... PCSX2 would not overwrite, it would add its own number.
    const std::string base = "Shadow of Rome " + stamp();
    std::filesystem::path file = dir / (base + ".png");
    for (int i = 2; std::filesystem::exists(file, ec) && i < 100; ++i)
        file = dir / (base + " " + std::to_string(i) + ".png");
    const std::u8string u8 = file.u8string();
    const std::string utf8(u8.begin(), u8.end()); // sor.exe runs with UTF-8 as its code page (sor.manifest)

    bool ok = sorGpuPhoto(utf8.c_str());
    if (!ok)
    {
        Image shot = LoadImageFromScreen();
        ok = shot.data && ExportImage(shot, utf8.c_str());
        UnloadImage(shot);
    }
    if (ok)
        PlaySoundW(L"SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
    std::printf("[sor] photo: %s %s\n", ok ? "saved" : "FAILED", utf8.c_str());
    std::fflush(stdout);
}
