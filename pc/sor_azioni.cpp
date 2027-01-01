// The start screen's actions that are not settings (11/12/2026): SETTINGS > OPTIONS > UPDATES and REPORT A PROBLEM,
// the same as the launcher's (Launcher.cs CheckUpdates, ReportProblem, MakeReport, SystemReport, Scrub).
//
// Kept apart from sor_settings.cpp because it needs windows.h, whose names clash with raylib's.
//
// UPDATES asks GitHub for the newest release in a thread of its own, through Windows' own curl.exe (Windows 10 1803 and
// later), so the menu never waits; a second press, once a newer version is known, opens its download page.
// REPORT A PROBLEM puts the logs, the settings files, the newest black box and a sheet about the PC (system.txt) into a
// zip on the desktop (next to the game when there is no desktop), with the Windows user name taken out of every text,
// shows the zip in Explorer and opens the GitHub form for a new problem. No saves and no disc image go in. The zip is
// made by Windows' own tar.exe.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <shobjidl.h>
#include <tlhelp32.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <chrono>
#include <map>
#include <regex>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

// A path's last part as UTF-8 text (u8string gives char8_t in C++20).
static std::string u8name(const fs::path &p)
{
    const auto u = p.filename().u8string();
    return std::string(u.begin(), u.end());
}

namespace
{
    // The version of the whole port, as Launcher.cs Version (CHANGELOG.md): keep the two equal.
    const char *const kVersion = "2.9.6";
    const char *const kReleasesApi = "https://api.github.com/repos/Korvonordico/shadow-of-rome-recompiled/releases/latest";
    const char *const kReleasesPage = "https://github.com/Korvonordico/shadow-of-rome-recompiled/releases/latest";
    const char *const kReportUrl = "https://github.com/Korvonordico/shadow-of-rome-recompiled/issues/new?template=game-problem.yml";

    std::mutex g_lock;
    std::string g_message;           // the newest result, for the menu's message line
    bool g_messageNew = false;
    std::atomic<bool> g_checking{false};
    std::string g_latestUrl;         // a newer version's page, once known

    void say(const std::string &m)
    {
        std::lock_guard<std::mutex> lk(g_lock);
        g_message = m;
        g_messageNew = true;
        std::printf("[sor] start screen: %s\n", m.c_str());
        std::fflush(stdout);
    }

    fs::path gameDir()
    {
        wchar_t p[MAX_PATH * 4];
        const DWORD n = GetModuleFileNameW(nullptr, p, static_cast<DWORD>(sizeof p / sizeof p[0]));
        return n ? fs::path(std::wstring(p, n)).parent_path() : fs::current_path();
    }

    // A program run hidden (no console window), waited for up to ms. Returns its exit code, -1 when it could not run.
    int runHidden(const std::wstring &commandLine, const fs::path &folder, DWORD ms)
    {
        STARTUPINFOW si{};
        si.cb = sizeof si;
        PROCESS_INFORMATION pi{};
        std::wstring cl = commandLine;
        if (!CreateProcessW(nullptr, cl.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                            folder.empty() ? nullptr : folder.c_str(), &si, &pi))
            return -1;
        DWORD code = static_cast<DWORD>(-1);
        if (WaitForSingleObject(pi.hProcess, ms) == WAIT_OBJECT_0)
            GetExitCodeProcess(pi.hProcess, &code);
        else
            TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return static_cast<int>(code);
    }

    fs::path systemTool(const wchar_t *exe)
    {
        wchar_t sys[MAX_PATH];
        const UINT n = GetSystemDirectoryW(sys, MAX_PATH);
        return fs::path(std::wstring(sys, n)) / exe;
    }

    std::string readAll(const fs::path &p)
    {
        std::ifstream f(p, std::ios::binary);
        std::ostringstream s;
        s << f.rdbuf();
        return s.str();
    }

    // "2.10.1" against "2.9.5", number by number.
    bool newer(const std::string &a, const std::string &b)
    {
        std::istringstream sa(a), sb(b);
        for (;;)
        {
            std::string x, y;
            const bool ha = static_cast<bool>(std::getline(sa, x, '.')), hb = static_cast<bool>(std::getline(sb, y, '.'));
            if (!ha && !hb)
                return false;
            const long nx = ha ? std::atol(x.c_str()) : 0, ny = hb ? std::atol(y.c_str()) : 0;
            if (nx != ny)
                return nx > ny;
        }
    }

    // The value of "key": "value" in a JSON text (enough for GitHub's release answer).
    std::string jsonValue(const std::string &json, const char *key)
    {
        const std::string k = std::string("\"") + key + "\"";
        size_t p = json.find(k);
        if (p == std::string::npos)
            return "";
        p = json.find(':', p + k.size());
        if (p == std::string::npos)
            return "";
        p = json.find('"', p);
        if (p == std::string::npos)
            return "";
        const size_t e = json.find('"', p + 1);
        return e == std::string::npos ? "" : json.substr(p + 1, e - p - 1);
    }

    void checkThread()
    {
        std::string json;
        if (const char *fake = std::getenv("SOR_FAKE_RELEASE"); fake && *fake) // tests only, as the launcher
            json = fake;
        else
        {
            wchar_t tmp[MAX_PATH];
            GetTempPathW(MAX_PATH, tmp);
            const fs::path out = fs::path(tmp) / L"sor-release.json";
            std::error_code ec;
            fs::remove(out, ec);
            const std::wstring cl = L"\"" + systemTool(L"curl.exe").wstring() +
                                    L"\" -s -f -m 15 -H \"User-Agent: ShadowOfRomeRecompiled-Game\" -o \"" + out.wstring() +
                                    L"\" " + std::wstring(kReleasesApi, kReleasesApi + std::strlen(kReleasesApi));
            if (runHidden(cl, {}, 20000) == 0)
                json = readAll(out);
            fs::remove(out, ec);
        }
        std::string tag = jsonValue(json, "tag_name");
        if (!tag.empty() && (tag[0] == 'v' || tag[0] == 'V'))
            tag.erase(0, 1);
        if (tag.empty() || !std::isdigit(static_cast<unsigned char>(tag[0])))
            say("COULD NOT CHECK FOR UPDATES - CHECK YOUR INTERNET CONNECTION AND TRY AGAIN");
        else if (newer(tag, kVersion))
        {
            std::string page = jsonValue(json, "html_url");
            if (page.rfind("https://github.com/", 0) != 0 || page.find("/releases/tag/") == std::string::npos)
                page = kReleasesPage;
            {
                std::lock_guard<std::mutex> lk(g_lock);
                g_latestUrl = page;
            }
            say("VERSION " + tag + " IS OUT - PRESS ENTER ON UPDATES TO OPEN THE DOWNLOAD PAGE");
        }
        else
            say(std::string("YOU HAVE THE LATEST VERSION (") + kVersion + ")");
        g_checking = false;
    }

    // ---- the report ----

    std::string lower(std::string s)
    {
        for (char &c : s)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    // The Windows user name taken out, as Launcher.cs Scrub: the profile folder becomes %USERPROFILE%, and any other
    // \Users\<name> becomes \Users\<user>. Without case.
    std::string scrub(std::string t)
    {
        char home[MAX_PATH * 2] = {}, user[256] = {};
        GetEnvironmentVariableA("USERPROFILE", home, sizeof home);
        DWORD un = sizeof user;
        GetUserNameA(user, &un);
        auto replaceAll = [&](const std::string &what, const std::string &with, bool needEnd)
        {
            if (what.size() < 2)
                return;
            const std::string lw = lower(what);
            std::string lt = lower(t);
            for (size_t p = lt.find(lw); p != std::string::npos; p = lt.find(lw, p + with.size()))
            {
                const size_t e = p + what.size();
                if (needEnd && e < t.size() && !(t[e] == '\\' || t[e] == '/' || t[e] == '"' || std::isspace(static_cast<unsigned char>(t[e]))))
                    continue;
                t.replace(p, what.size(), with);
                lt.replace(p, what.size(), with);
            }
        };
        if (std::strlen(home) > 3)
        {
            replaceAll(home, "%USERPROFILE%", false);
            std::string fwd = home;
            std::replace(fwd.begin(), fwd.end(), '\\', '/');
            replaceAll(fwd, "%USERPROFILE%", false);
        }
        if (*user)
        {
            replaceAll(std::string("\\Users\\") + user, "\\Users\\<user>", true);
            replaceAll(std::string("/Users/") + user, "/Users/<user>", true);
        }
        return t;
    }

    std::string reg(const char *key, const char *value)
    {
        char buf[512] = {};
        DWORD n = sizeof buf;
        if (RegGetValueA(HKEY_LOCAL_MACHINE, key, value, RRF_RT_REG_SZ, nullptr, buf, &n) != ERROR_SUCCESS)
            return "?";
        return buf;
    }

    std::string systemReport()
    {
        std::ostringstream s;
        char when[64];
        const std::time_t now = std::time(nullptr);
        std::strftime(when, sizeof when, "%Y-%m-%d %H:%M", std::localtime(&now));
        s << "Shadow of Rome Recompiled " << kVersion << "  -  report made " << when << " (local time), from the game's start screen\r\n";
        s << "No saves and no disc image are in this report; the Windows user name is taken out of every file.\r\n\r\n";
        const char *nt = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
        std::string product = reg(nt, "ProductName"); // Windows 11 still writes "Windows 10" there: the build tells
        if (std::atoi(reg(nt, "CurrentBuild").c_str()) >= 22000 && product.rfind("Windows 10", 0) == 0)
            product.replace(0, 10, "Windows 11");
        s << "Windows:     " << product << " " << reg(nt, "DisplayVersion") << " (build " << reg(nt, "CurrentBuild") << ")\r\n";
        SYSTEM_INFO si{};
        GetNativeSystemInfo(&si);
        s << "Processor:   " << reg("HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString") << "  -  "
          << si.dwNumberOfProcessors << " threads  -  SSE4.1 " << (IsProcessorFeaturePresent(37) ? "yes" : "no")
          << "  -  AVX2 " << (IsProcessorFeaturePresent(40) ? "yes" : "no (or Windows too old to say)") << "\r\n";
        MEMORYSTATUSEX ms{};
        ms.dwLength = sizeof ms;
        if (GlobalMemoryStatusEx(&ms))
            s << "Memory:      " << (ms.ullTotalPhys >> 20) / 1024.0 << " GB, " << (ms.ullAvailPhys >> 20) / 1024.0 << " GB free\r\n";
        DISPLAY_DEVICEA dd{};
        dd.cb = sizeof dd;
        std::vector<std::string> cards;
        for (DWORD i = 0; EnumDisplayDevicesA(nullptr, i, &dd, 0); ++i)
        {
            if (std::find(cards.begin(), cards.end(), std::string(dd.DeviceString)) == cards.end())
                cards.push_back(dd.DeviceString);
            dd.cb = sizeof dd;
        }
        for (const std::string &c : cards)
            s << "Video card:  " << c << "\r\n";
        s << "Screen:      " << GetSystemMetrics(SM_CXSCREEN) << " x " << GetSystemMetrics(SM_CYSCREEN) << "\r\n";
        const fs::path d = gameDir();
        std::error_code ec;
        for (const char *f : {"sor.exe", "sor-usa.exe", "sor-gs.dll", "sor-vu.dll", "ShadowOfRome.exe"})
        {
            const fs::path p = d / f;
            if (fs::exists(p, ec))
                s << "File:        " << f << "  " << fs::file_size(p, ec) << " bytes\r\n";
        }
        return s.str();
    }

    void addText(const fs::path &dir, const std::string &name, const std::string &text)
    {
        const fs::path p = dir / fs::u8path(name);
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        std::ofstream(p, std::ios::binary) << scrub(text);
    }

    // A file into the report: texts (.txt .ini .log) go through scrub, the rest as it is. A file in use or unreadable is
    // left out; the rest of the report still goes.
    void addFile(const fs::path &dir, const fs::path &from, const std::string &name)
    {
        std::error_code ec;
        if (!fs::is_regular_file(from, ec))
            return;
        const std::string ext = lower(from.extension().string());
        if (ext == ".txt" || ext == ".ini" || ext == ".log")
            addText(dir, name, readAll(from));
        else
        {
            const fs::path p = dir / fs::u8path(name);
            fs::create_directories(p.parent_path(), ec);
            fs::copy_file(from, p, fs::copy_options::overwrite_existing, ec);
        }
    }

    fs::path desktop()
    {
        wchar_t p[MAX_PATH];
        if (SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, p) == S_OK)
            return fs::path(p);
        return {};
    }

    // The zip made in outDir; an empty path when it could not be made.
    fs::path makeReport(const fs::path &outDir)
    {
        std::error_code ec;
        if (outDir.empty() || !fs::is_directory(outDir, ec))
            return {};
        char stamp[32];
        const std::time_t now = std::time(nullptr);
        std::strftime(stamp, sizeof stamp, "%Y-%m-%d_%H-%M-%S", std::localtime(&now));
        const fs::path zip = outDir / (std::string("ShadowOfRome-report-") + stamp + ".zip");
        wchar_t tmp[MAX_PATH];
        GetTempPathW(MAX_PATH, tmp);
        const fs::path work = fs::path(tmp) / (std::string("sor-report-") + stamp);
        fs::remove_all(work, ec);
        fs::create_directories(work, ec);
        const fs::path d = gameDir();
        addText(work, "system.txt", systemReport());
        for (const char *sub : {"logs", "gpu-data/logs"})
            if (fs::is_directory(d / sub, ec))
                for (const auto &e : fs::directory_iterator(d / sub, ec))
                    addFile(work, e.path(), std::string(sub) + "/" + u8name(e.path()));
        for (const char *n : {"launcher.ini", "settings.ini", "start-screen.ini", "ShadowOfRome.ini", "ReShade.ini", "ReShade.log"})
            addFile(work, d / n, n);
        if (fs::is_directory(d / "blackbox", ec)) // only the newest black box (F9, a freeze or a crash)
        {
            fs::path last;
            fs::file_time_type lt{};
            for (const auto &e : fs::directory_iterator(d / "blackbox", ec))
                if (e.is_directory(ec) && (last.empty() || e.last_write_time(ec) > lt))
                {
                    last = e.path();
                    lt = e.last_write_time(ec);
                }
            if (!last.empty())
                for (const auto &e : fs::directory_iterator(last, ec))
                    addFile(work, e.path(), "blackbox/" + u8name(last) + "/" + u8name(e.path()));
        }
        const fs::path part = zip.wstring() + L".part.zip";
        fs::remove(part, ec);
        const std::wstring cl = L"\"" + systemTool(L"tar.exe").wstring() + L"\" -a -c -f \"" + part.wstring() + L"\" .";
        const int code = runHidden(cl, work, 60000);
        fs::remove_all(work, ec);
        if (code != 0 || !fs::exists(part, ec) || fs::file_size(part, ec) == 0)
        {
            fs::remove(part, ec);
            return {};
        }
        fs::rename(part, zip, ec);
        return ec ? fs::path{} : zip;
    }
}

// UPDATES on the start screen: a first press checks GitHub in the background; once a newer version is known, the
// next press opens its download page.
const char *sorVersione() { return kVersion; }   // the start screen shows it (sor_inizio.cpp)
void sorAzioneUpdates()
{
    std::string url;
    {
        std::lock_guard<std::mutex> lk(g_lock);
        url = g_latestUrl;
    }
    if (!url.empty())
    {
        if (reinterpret_cast<INT_PTR>(ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32)
            say("THE DOWNLOAD PAGE IS OPEN IN YOUR BROWSER");
        else
            say("COULD NOT OPEN THE BROWSER - THE PAGE IS ON GITHUB: KORVONORDICO/SHADOW-OF-ROME-RECOMPILED");
        return;
    }
    if (g_checking.exchange(true))
        return;
    say("CHECKING GITHUB FOR A NEWER VERSION...");
    std::thread(checkThread).detach();
}

// REPORT A PROBLEM on the start screen. The menu shows its message; the zip takes a moment (the menu waits for it).
void sorAzioneReport()
{
    fs::path zip = makeReport(desktop());
    std::string where = "ON YOUR DESKTOP";
    if (zip.empty())
    {
        zip = makeReport(gameDir());
        where = "NEXT TO THE GAME";
    }
    if (zip.empty())
    {
        say("COULD NOT MAKE THE REPORT - ATTACH logs\\run-1.txt INSTEAD");
        return;
    }
    std::printf("[sor] start screen: report made (%s)\n", u8name(zip).c_str());
    if (!std::getenv("SOR_REPORT_TEST")) // a test makes the zip only
    {
        const std::wstring args = L"/select,\"" + zip.wstring() + L"\"";
        ShellExecuteW(nullptr, L"open", L"explorer.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(ShellExecuteA(nullptr, "open", kReportUrl, nullptr, nullptr, SW_SHOWNORMAL)) > 32)
        {
            say("REPORT SAVED " + where + " - DRAG THE ZIP INTO THE GITHUB PAGE THAT OPENED");
            return;
        }
    }
    say("REPORT SAVED " + where + " - ATTACH THE ZIP TO A NEW ISSUE ON GITHUB");
}

// The newest message of an action, once: true and the text when there is a new one.
bool sorAzioneMessaggio(std::string &out)
{
    std::lock_guard<std::mutex> lk(g_lock);
    if (!g_messageNew)
        return false;
    g_messageNew = false;
    out = g_message;
    return true;
}

// ---- OPTIONS > SAVES (11/12/2026): the launcher's copies of the memory cards (Launcher.cs BackupSaves, PruneBackups,
// ReplaceSaves, CopyNow, PutBack), with the same folders and names, so the launcher and the menu share them. The cards
// of each disc are the folders mc0 and mc1 in its disco folder; a copy is a folder in saves-backup next to the game,
// "2026-11-19 14-50-12 EUROPEAN AT PLAY" with mc0 and mc1 inside, and the newest 10 of each disc are kept. The start
// screen shows before the game reads its cards, so they can be replaced there; another game window open stops PUT
// BACK, as in the launcher.
namespace
{
    struct Disc
    {
        const char *name, *disco, *elf, *serial;
    };
    const Disc kDiscs[] = {{"EUROPEAN", "disco", "SLES_529.50.pc", "SLES-52950"}, {"AMERICAN", "disco-usa", "SLUS_209.02.pc", "SLUS-20902"}};
    const char *const kCards[] = {"mc0", "mc1"};
    const int kCopiesKept = 10;
    const char *const kSavesReadOnly = "COULD NOT CHANGE THE SAVES - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";

    struct Copy
    {
        fs::path folder;
        std::string name, stamp, why; // stamp: "2026-11-19 14-50-12"
        int disc = 0;
    };
    std::vector<Copy> g_copies; // newest first, as the menu shows them

    std::string u8(const fs::path &p)
    {
        const auto u = p.u8string();
        return std::string(u.begin(), u.end());
    }

    // The game's folder, or SOR_SAVES_ROOT for tests (a folder with its own disco and saves-backup).
    fs::path savesRoot()
    {
        const char *t = std::getenv("SOR_SAVES_ROOT");
        return t && *t ? fs::u8path(t) : gameDir();
    }

    fs::path backupDir() { return savesRoot() / "saves-backup"; }

    // disco next to the game (the ready-made package), or ..\disco when the game was built with scripts/setup.sh
    fs::path discoOf(int d)
    {
        std::error_code ec;
        const fs::path up = (savesRoot() / ".." / kDiscs[d].disco).lexically_normal();
        return fs::exists(up / kDiscs[d].elf, ec) ? up : savesRoot() / kDiscs[d].disco;
    }

    // Every file under root: its path inside root (lower case, as Windows) -> its full path.
    std::map<std::string, fs::path> filesIn(const fs::path &root)
    {
        std::map<std::string, fs::path> m;
        std::error_code ec;
        if (!fs::is_directory(root, ec))
            return m;
        for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file(ec))
                m[lower(u8(it->path().lexically_relative(root)))] = it->path();
        return m;
    }

    bool hasSaves(const fs::path &folder)
    {
        for (const char *c : kCards)
            if (!filesIn(folder / c).empty())
                return true;
        return false;
    }

    // Two folders with mc0 and mc1: the same files, byte for byte.
    bool sameSaves(const fs::path &a, const fs::path &b)
    {
        for (const char *c : kCards)
        {
            const auto fa = filesIn(a / c), fb = filesIn(b / c);
            if (fa.size() != fb.size())
                return false;
            for (const auto &[key, path] : fa)
            {
                const auto o = fb.find(key);
                if (o == fb.end() || readAll(path) != readAll(o->second))
                    return false;
            }
        }
        return true;
    }

    std::vector<Copy> listCopies()
    {
        std::vector<Copy> list;
        std::error_code ec;
        if (!fs::is_directory(backupDir(), ec))
            return list;
        static const std::regex pattern(R"(^(\d{4}-\d{2}-\d{2} \d{2}-\d{2}-\d{2}) ([A-Z]+)(?: (.+))?$)");
        for (const auto &e : fs::directory_iterator(backupDir(), ec))
        {
            std::smatch m;
            const std::string n = u8name(e.path());
            if (!e.is_directory(ec) || !std::regex_match(n, m, pattern))
                continue;
            for (int d = 0; d < 2; ++d)
                if (m[2].str() == kDiscs[d].name)
                    list.push_back(Copy{e.path(), n, m[1].str(), m[3].str(), d});
        }
        // newest first; the time leads each name, so the names in reverse order (Launcher.cs ListBackups)
        std::sort(list.begin(), list.end(), [](const Copy &a, const Copy &b) { return a.name > b.name; });
        return list;
    }

    std::string stampOf(std::time_t t)
    {
        char b[32];
        std::strftime(b, sizeof b, "%Y-%m-%d %H-%M-%S", std::localtime(&t));
        return b;
    }

    std::time_t timeOf(const std::string &stamp)
    {
        std::tm tm{};
        if (std::sscanf(stamp.c_str(), "%d-%d-%d %d-%d-%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min,
                        &tm.tm_sec) != 6)
            return 0;
        tm.tm_year -= 1900;
        tm.tm_mon -= 1;
        tm.tm_isdst = -1;
        return std::mktime(&tm);
    }

    // "11 DEC 21:48", as the launcher shows a copy.
    std::string whenText(const std::string &stamp)
    {
        static const char *const months[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
        int y = 0, mo = 1, d = 1, h = 0, mi = 0, se = 0;
        std::sscanf(stamp.c_str(), "%d-%d-%d %d-%d-%d", &y, &mo, &d, &h, &mi, &se);
        char b[32];
        std::snprintf(b, sizeof b, "%d %s %02d:%02d", d, months[std::clamp(mo, 1, 12) - 1], h, mi);
        return b;
    }

    void copyFolder(const fs::path &from, const fs::path &to)
    {
        fs::create_directories(to);
        fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    }

    void pruneCopies(int d);

    // A copy of one disc's saves (Launcher.cs BackupSaves): false when it has none, or when they are the same as its
    // newest copy (then sameStamp is that copy's time). Throws when the folder cannot be written.
    bool backupSaves(int d, const char *why, std::string *sameStamp)
    {
        const fs::path from = discoOf(d);
        if (!hasSaves(from))
            return false;
        const std::vector<Copy> all = listCopies();
        const Copy *newest = nullptr;
        for (const Copy &c : all)
            if (c.disc == d)
            {
                newest = &c;
                break;
            }
        if (newest && sameSaves(from, newest->folder))
        {
            if (sameStamp)
                *sameStamp = newest->stamp;
            return false;
        }
        fs::create_directories(backupDir());
        std::time_t when = std::time(nullptr);
        if (newest && when <= timeOf(newest->stamp)) // always after this disc's newest copy: two copies in one second, or
            when = timeOf(newest->stamp) + 1;         // the clock put back an hour
        std::string name;
        for (;; ++when)
        {
            name = stampOf(when) + " " + kDiscs[d].name + " " + why;
            if (!fs::exists(backupDir() / fs::u8path(name)))
                break;
        }
        const fs::path making = backupDir() / fs::u8path("_making " + name); // the copy appears whole or not at all
        fs::remove_all(making);
        for (const char *c : kCards)
            if (fs::is_directory(from / c))
                copyFolder(from / c, making / c);
        fs::rename(making, backupDir() / fs::u8path(name));
        pruneCopies(d); // the newest 10 of this disc, as the launcher after every copy
        return true;
    }

    void pruneCopies(int d)
    {
        std::error_code ec;
        int seen = 0;
        for (const Copy &c : listCopies())
            if (c.disc == d && ++seen > kCopiesKept)
                fs::remove_all(c.folder, ec);
        std::vector<fs::path> halfway; // a copy stopped halfway (the PC turned off), an hour old
        for (const auto &e : fs::directory_iterator(backupDir(), ec))
        {
            if (u8name(e.path()).rfind("_making ", 0) != 0)
                continue;
            const auto t = e.last_write_time(ec);
            if (!ec && t < fs::file_time_type::clock::now() - std::chrono::hours(1))
                halfway.push_back(e.path());
        }
        for (const fs::path &p : halfway)
            fs::remove_all(p, ec);
    }

    // The saves in `from` (its mc0 and mc1) take the place of those in `disco`. Each card is copied next to the old one
    // first and then swapped in: a stop halfway leaves whole cards, never half a card (Launcher.cs ReplaceSaves).
    void replaceSaves(const fs::path &from, const fs::path &disco)
    {
        fs::create_directories(disco);
        for (const char *c : kCards)
        {
            const fs::path src = from / c, dst = disco / c;
            fs::path fresh = dst, old = dst;
            fresh += ".new";
            old += ".old";
            fs::remove_all(fresh);
            if (fs::is_directory(src))
                copyFolder(src, fresh);
            else
                fs::create_directories(fresh); // a card the copy did not have: empty, as it was then
            fs::remove_all(old);
            if (fs::exists(dst))
                fs::rename(dst, old);
            fs::rename(fresh, dst);
            std::error_code ec;
            fs::remove_all(old, ec);
        }
    }

    // Another game window open (of either disc) uses its saves: as Launcher.cs GameRunning, without this one.
    bool otherGameOpen()
    {
        const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE)
            return false;
        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof pe;
        bool found = false;
        const DWORD me = GetCurrentProcessId();
        for (BOOL ok = Process32FirstW(snap, &pe); ok && !found; ok = Process32NextW(snap, &pe))
            found = pe.th32ProcessID != me && (_wcsicmp(pe.szExeFile, L"sor.exe") == 0 || _wcsicmp(pe.szExeFile, L"sor-usa.exe") == 0);
        CloseHandle(snap);
        return found;
    }
}

bool sorSalviProvaPcsx2(const std::string &st);

int sorSalviElenco();

// ---- OPTIONS > SAVES > FROM AN OLD FOLDER and FROM PCSX2 (12/12/2026), as Launcher.cs FromOldFolder, FromPcsx2,
// Ps2Card, SavesOnCard, Pcsx2CardFolders and CardsIn: the same checks, the same choices and the same files written, so
// the two agree (tested side by side on the same cards). PCSX2's cards are only read, never written.
namespace
{
    const std::time_t kNoTime = std::numeric_limits<std::time_t>::min();
    const char *const kGameOpen = "CLOSE THE OTHER GAME WINDOW FIRST - ITS SAVES ARE IN USE";

    // "3 DEC 21:05", as the launcher shows a save's time.
    std::string whenOf(std::time_t t)
    {
        static const char *const months[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
        if (t == kNoTime)
            return "1 JAN 00:00";
        const std::tm *tm = std::localtime(&t);
        if (!tm)
            return "1 JAN 00:00";
        char b[32];
        std::snprintf(b, sizeof b, "%d %s %02d:%02d", tm->tm_mday, months[std::clamp(tm->tm_mon, 0, 11)], tm->tm_hour, tm->tm_min);
        return b;
    }

    std::string join(const std::vector<std::string> &v, const char *sep)
    {
        std::string r;
        for (size_t i = 0; i < v.size(); ++i)
            r += (i ? sep : "") + v[i];
        return r;
    }

    // BESLES-52950SOR: the region letters, then the serial (Launcher.cs DiscOfSave). -1: not Shadow of Rome.
    int discOfSave(const std::string &name)
    {
        if (name.size() <= 2)
            return -1;
        const std::string rest = lower(name.substr(2));
        for (int d = 0; d < 2; ++d)
            if (rest.rfind(lower(kDiscs[d].serial), 0) == 0)
                return d;
        return -1;
    }

    bool samePath(const fs::path &a, const fs::path &b)
    {
        auto norm = [](const fs::path &p)
        {
            std::error_code ec;
            fs::path x = fs::absolute(p, ec).lexically_normal();
            std::string s = lower(u8(x));
            while (s.size() > 3 && (s.back() == '\\' || s.back() == '/'))
                s.pop_back();
            return s;
        };
        return norm(a) == norm(b);
    }

    std::time_t fileTime(const fs::path &p)
    {
        WIN32_FILE_ATTRIBUTE_DATA a{};
        if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a))
            return kNoTime;
        const unsigned long long t = (static_cast<unsigned long long>(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
        return static_cast<std::time_t>((t - 116444736000000000ULL) / 10000000ULL);
    }

    std::vector<fs::path> sortedIn(const fs::path &folder, bool folders)
    {
        std::vector<fs::path> v;
        std::error_code ec;
        for (const auto &e : fs::directory_iterator(folder, ec))
            if (folders ? e.is_directory(ec) : e.is_regular_file(ec))
                v.push_back(e.path());
        std::sort(v.begin(), v.end(), [](const fs::path &x, const fs::path &y) { return lower(u8name(x)) < lower(u8name(y)); });
        return v;
    }

    std::string fromOldFolder(const fs::path &old, int &code)
    {
        if (otherGameOpen())
        {
            code = 4;
            return kGameOpen;
        }
        std::vector<std::pair<int, fs::path>> found;
        for (int d = 0; d < 2; ++d)
            if (hasSaves(old / kDiscs[d].disco))
                found.push_back({d, old / kDiscs[d].disco});
        if (found.empty() && hasSaves(old)) // which disc, from the names of the saves (BESLES-52950SOR, BASLUS-20902SOR)
        {
            std::string names;
            for (const char *c : kCards)
                for (const fs::path &s : sortedIn(old / c, true))
                    names += lower(u8name(s)) + " ";
            for (int d = 0; d < 2; ++d)
                if (names.find(lower(kDiscs[d].serial)) != std::string::npos)
                {
                    found.push_back({d, old});
                    break;
                }
        }
        if (found.empty())
        {
            code = 3;
            return "NO SAVES IN THAT FOLDER - CHOOSE THE FOLDER OF THE OLD VERSION";
        }
        for (const auto &[d, f] : found)
            if (samePath(f, discoOf(d)))
            {
                code = 3;
                return "THOSE ARE THE SAVES OF THIS FOLDER - CHOOSE THE OLD VERSION";
            }
        std::vector<std::string> taken;
        for (const auto &[d, f] : found)
        {
            const fs::path here = discoOf(d);
            if (sameSaves(f, here))
                continue;
            backupSaves(d, "BEFORE OLD FOLDER", nullptr);
            replaceSaves(f, here);
            taken.push_back(kDiscs[d].name);
        }
        if (taken.empty())
        {
            code = 2;
            return "THE SAVES THERE ARE THE SAME AS HERE - NOTHING CHANGED";
        }
        code = 0;
        return join(taken, " AND ") + " SAVES TAKEN FROM THE OLD FOLDER - THOSE OF BEFORE ARE A COPY";
    }

    // A .ps2 card, read only (Launcher.cs Ps2Card). Superblock: page_len u16 at 0x28, pages_per_cluster 0x2A,
    // clusters_per_card u32 0x30, alloc_offset 0x34, rootdir_cluster 0x3C, ifc_list 32 x u32 at 0x50. FAT entries: bit
    // 31 = in use, the rest the next cluster (0x7FFFFFFF: the end); a directory entry is 512 bytes: mode u16 at 0
    // (0x8000 exists, 0x20 folder, 0x10 file), length u32 at 4, cluster u32 at 0x10, modified at 0x18 (sec min hour day
    // month year u16, Japan time), name at 0x40 (32 bytes).
    struct CardError : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    uint32_t le(const std::vector<uint8_t> &b, size_t at, int n)
    {
        if (at + n > b.size())
            throw CardError("past the end");
        uint32_t v = 0;
        for (int i = n - 1; i >= 0; --i)
            v = (v << 8) | b[at + i];
        return v;
    }

    class Ps2Card
    {
        const std::vector<uint8_t> &raw;
        uint32_t pageLen = 0, perCluster = 0, rawPage = 0, clusterLen = 0, alloc = 0, root = 0, ifc[32] = {};

    public:
        struct Entry
        {
            uint32_t mode = 0, length = 0, cluster = 0;
            std::string name;
            std::time_t when = kNoTime;
        };

        explicit Ps2Card(const std::vector<uint8_t> &data) : raw(data)
        {
            if (data.size() < 0x154 || std::memcmp(data.data(), "Sony PS2 Memory Card Format ", 28) != 0)
                throw CardError("not a PS2 memory card");
            pageLen = le(data, 0x28, 2);
            perCluster = le(data, 0x2A, 2);
            const uint32_t clusters = le(data, 0x30, 4);
            if (pageLen != 512 || perCluster < 1 || perCluster > 16)
                throw CardError("unknown card layout");
            rawPage = static_cast<uint64_t>(clusters) * perCluster * pageLen == data.size() ? pageLen : pageLen + pageLen / 32; // with ECC: 528
            clusterLen = pageLen * perCluster;
            alloc = le(data, 0x34, 4);
            root = le(data, 0x3C, 4);
            for (int i = 0; i < 32; ++i)
                ifc[i] = le(data, 0x50 + i * 4, 4);
        }

        uint32_t rootCluster() const { return root; }

        std::vector<uint8_t> cluster(uint32_t c) const
        {
            std::vector<uint8_t> b(clusterLen);
            for (uint32_t p = 0; p < perCluster; ++p)
            {
                const uint64_t at = (static_cast<uint64_t>(c) * perCluster + p) * rawPage;
                if (at + pageLen > raw.size())
                    throw CardError("cluster out of the card");
                std::memcpy(b.data() + p * pageLen, raw.data() + at, pageLen);
            }
            return b;
        }

        uint32_t fat(uint32_t n) const
        {
            const uint32_t per = clusterLen / 4, i = n / per / per;
            if (i >= 32)
                throw CardError("FAT out of range");
            const uint32_t fatCluster = le(cluster(ifc[i]), (n / per % per) * 4, 4);
            return le(cluster(fatCluster), (n % per) * 4, 4);
        }

        std::vector<uint8_t> read(uint32_t first, uint64_t length) const
        {
            std::vector<uint8_t> o;
            uint32_t c = first;
            int guard = 0;
            while (o.size() < length)
            {
                if (++guard > 20000)
                    throw CardError("a loop in the card's FAT");
                const std::vector<uint8_t> b = cluster(c + alloc);
                o.insert(o.end(), b.begin(), b.begin() + static_cast<size_t>(std::min<uint64_t>(b.size(), length - o.size())));
                if (o.size() >= length)
                    break;
                const uint32_t e = fat(c);
                if ((e & 0x80000000u) == 0 || (e & 0x7FFFFFFFu) == 0x7FFFFFFFu)
                    throw CardError("a file cut short");
                c = e & 0x7FFFFFFFu;
            }
            return o;
        }

        // Japan time to the real moment; a date that does not exist gives kNoTime (the launcher's DateTime.MinValue).
        static std::time_t japan(int y, int mo, int d, int h, int mi, int s)
        {
            if (y < 1970 || y > 9999 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 59)
                return kNoTime;
            std::tm t{};
            t.tm_year = y - 1900;
            t.tm_mon = mo - 1;
            t.tm_mday = d;
            t.tm_hour = h;
            t.tm_min = mi;
            t.tm_sec = s;
            const __time64_t u = _mkgmtime64(&t);
            if (u == -1 || t.tm_mday != d || t.tm_mon != mo - 1) // 31 April moves to 1 May: no such day
                return kNoTime;
            return static_cast<std::time_t>(u - 9 * 3600);
        }

        static Entry parse(const std::vector<uint8_t> &b, size_t at)
        {
            Entry e;
            e.mode = le(b, at, 2);
            e.length = le(b, at + 4, 4);
            e.cluster = le(b, at + 0x10, 4);
            for (int n = 0; n < 32 && le(b, at + 0x40 + n, 1) != 0; ++n)
                e.name += b[at + 0x40 + n] < 128 ? static_cast<char>(b[at + 0x40 + n]) : '?';
            e.when = japan(static_cast<int>(le(b, at + 0x1E, 2)), b[at + 0x1D], b[at + 0x1C], b[at + 0x1B], b[at + 0x1A], b[at + 0x19]);
            return e;
        }

        // count: the folder's entry in its parent says how many entries it has (the root: its own "." entry)
        std::vector<Entry> list(uint32_t first, uint32_t count) const
        {
            if (count == 0)
                count = parse(read(first, 512), 0).length;
            if (count < 1 || count > 4096)
                throw CardError("a broken folder");
            const std::vector<uint8_t> all = read(first, count * 512ULL);
            std::vector<Entry> v;
            for (uint32_t i = 0; i < count; ++i)
            {
                Entry e = parse(all, i * 512ULL);
                if ((e.mode & 0x8000) && e.name != "." && e.name != "..")
                    v.push_back(e);
            }
            return v;
        }
    };

    struct Pcsx2Save
    {
        int disc = 0;
        std::string name;
        std::time_t when = kNoTime;
        std::vector<std::pair<std::string, std::vector<uint8_t>>> files; // name, bytes
    };

    bool validName(const std::string &n)
    {
        for (unsigned char c : n)
            if (c < 32 || std::strchr("\"<>|:*?\\/", c))
                return false;
        return true;
    }

    std::vector<Pcsx2Save> savesOnCard(const fs::path &card)
    {
        std::vector<Pcsx2Save> found;
        std::error_code ec;
        if (fs::is_directory(card, ec)) // a folder card
        {
            for (const fs::path &s : sortedIn(card, true))
            {
                Pcsx2Save save;
                save.disc = discOfSave(u8name(s));
                if (save.disc < 0)
                    continue;
                for (const fs::path &f : sortedIn(s, false))
                {
                    if (lower(u8name(f)).rfind("_pcsx2", 0) == 0)
                        continue;
                    const std::string bytes = readAll(f);
                    save.files.push_back({u8name(f), std::vector<uint8_t>(bytes.begin(), bytes.end())});
                    save.when = std::max(save.when, fileTime(f));
                }
                if (save.files.empty())
                    continue;
                save.name = u8name(s);
                found.push_back(std::move(save));
            }
            return found;
        }
        const auto size = fs::file_size(card, ec);
        if (ec || size < 1024 || size > 64ULL * 1024 * 1024)
            return found;
        const std::string text = readAll(card);
        const std::vector<uint8_t> data(text.begin(), text.end());
        const Ps2Card c(data);
        for (const Ps2Card::Entry &e : c.list(c.rootCluster(), 0))
        {
            if (!(e.mode & 0x20))
                continue;
            Pcsx2Save save;
            save.disc = discOfSave(e.name);
            if (save.disc < 0)
                continue;
            save.name = e.name;
            save.when = e.when;
            for (const Ps2Card::Entry &f : c.list(e.cluster, e.length))
            {
                if (!(f.mode & 0x10) || !validName(f.name))
                    continue;
                std::vector<uint8_t> bytes = c.read(f.cluster, f.length);
                auto same = std::find_if(save.files.begin(), save.files.end(), [&](const auto &x) { return lower(x.first) == lower(f.name); });
                if (same != save.files.end())
                    same->second = std::move(bytes); // the launcher's dictionary ignores case: the first name stays
                else
                    save.files.push_back({f.name, std::move(bytes)});
                if (f.when > save.when)
                    save.when = f.when;
            }
            if (!save.files.empty())
                found.push_back(std::move(save));
        }
        return found;
    }

    fs::path documents()
    {
        wchar_t p[MAX_PATH];
        return SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, p) == S_OK ? fs::path(p) : fs::path{};
    }

    // PCSX2 2.x and 1.x: Documents\PCSX2, its memcards folder or the one in its settings.
    std::vector<fs::path> pcsx2CardFolders()
    {
        std::vector<fs::path> dirs, out;
        const fs::path data = documents() / "PCSX2";
        {
            std::ifstream ini(data / "inis" / "PCSX2.ini");
            static const std::regex line(R"(^\s*MemoryCards\s*=\s*(.+?)\s*$)");
            std::string l;
            while (std::getline(ini, l))
            {
                if (!l.empty() && l.back() == '\r')
                    l.pop_back();
                std::smatch m;
                if (std::regex_match(l, m, line))
                {
                    const fs::path v = fs::u8path(m[1].str());
                    dirs.push_back(v.has_root_path() ? v : data / v);
                }
            }
        }
        dirs.push_back(data / "memcards");
        std::error_code ec;
        for (const fs::path &d : dirs)
            if (fs::is_directory(d, ec) && std::none_of(out.begin(), out.end(), [&](const fs::path &x) { return lower(u8(x)) == lower(u8(d)); }))
                out.push_back(d);
        return out;
    }

    std::vector<fs::path> cardsIn(const fs::path &folder)
    {
        std::vector<fs::path> cards;
        const std::vector<fs::path> files = sortedIn(folder, false);
        for (const char *ext : {".ps2", ".mcd", ".bin"})
            for (const fs::path &f : files)
                if (lower(f.extension().string()) == ext)
                    cards.push_back(f);
        std::error_code ec;
        for (const fs::path &d : sortedIn(folder, true))
            if (fs::exists(d / "_pcsx2_superblock", ec))
                cards.push_back(d);
        return cards;
    }

    // where: a memcards folder, a card (.ps2 file or a folder card), or nullptr for PCSX2's own folders. The code as in
    // the launcher: 0 taken, 2 the same as here, 3 nothing found, 4 the game is open, 6 no PCSX2 folder.
    std::string fromPcsx2(const fs::path *where, int &code)
    {
        if (otherGameOpen())
        {
            code = 4;
            return kGameOpen;
        }
        std::error_code ec;
        std::vector<fs::path> cards;
        if (!where)
            for (const fs::path &f : pcsx2CardFolders())
                for (const fs::path &c : cardsIn(f))
                    cards.push_back(c);
        else if (fs::is_regular_file(*where, ec) || fs::is_regular_file(*where / "_pcsx2_superblock", ec))
            cards.push_back(*where);
        else if (fs::is_directory(*where, ec))
            cards = cardsIn(*where);
        if (cards.empty())
        {
            code = where ? 3 : 6;
            return where ? "NO MEMORY CARDS THERE" : "NO PCSX2 MEMORY CARDS FOUND - CHOOSE ONE";
        }
        std::vector<Pcsx2Save> all;
        int unread = 0;
        for (const fs::path &c : cards)
            try
            {
                for (Pcsx2Save &s : savesOnCard(c))
                    all.push_back(std::move(s));
            }
            catch (...)
            {
                ++unread;
            }
        std::vector<int> order; // each disc's newest save, the discs in the order they first appear (GroupBy)
        std::map<int, size_t> best;
        for (size_t i = 0; i < all.size(); ++i)
        {
            const auto b = best.find(all[i].disc);
            if (b == best.end())
            {
                best[all[i].disc] = i;
                order.push_back(all[i].disc);
            }
            else if (all[i].when > all[b->second].when)
                b->second = i;
        }
        if (order.empty())
        {
            code = 3;
            return "NO SHADOW OF ROME SAVES ON " + std::to_string(cards.size()) + (cards.size() == 1 ? " PCSX2 CARD" : " PCSX2 CARDS") +
                   (unread > 0 ? " - " + std::to_string(unread) + " COULD NOT BE READ" : "");
        }
        std::vector<std::string> taken;
        static int made = 0;
        for (int d : order)
        {
            const Pcsx2Save &s = all[best[d]];
            const fs::path here = discoOf(d);
            const fs::path tmp = backupDir() / fs::u8path("_making pcsx2 " + std::to_string(std::time(nullptr)) + "-" + std::to_string(++made));
            struct Gone
            {
                fs::path p;
                ~Gone()
                {
                    std::error_code e;
                    fs::remove_all(p, e);
                }
            } gone{tmp};
            for (const char *c : kCards)
                if (fs::is_directory(here / c, ec))
                    copyFolder(here / c, tmp / c);
            const fs::path save = tmp / "mc0" / fs::u8path(s.name);
            fs::remove_all(save);
            fs::create_directories(save);
            for (const auto &[name, bytes] : s.files)
            {
                std::ofstream f(save / fs::u8path(name), std::ios::binary);
                f.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
                if (!f)
                    throw std::runtime_error("write");
            }
            if (fs::is_directory(here / "mc0", ec) && sameSaves(tmp, here))
                continue;
            backupSaves(d, "BEFORE PCSX2", nullptr);
            replaceSaves(tmp, here);
            taken.push_back(std::string(kDiscs[d].name) + " (" + whenOf(s.when) + ")");
        }
        if (taken.empty())
        {
            code = 2;
            return "THE PCSX2 SAVES ARE THE SAME AS HERE - NOTHING CHANGED";
        }
        code = 0;
        return join(taken, " AND ") + " SAVE TAKEN FROM PCSX2 - THOSE OF BEFORE ARE A COPY";
    }

    // Windows' own window to choose a file, over the game's (its owner, so it stays in front even in full screen).
    // An empty path: the player closed it.
    fs::path chooseFile(const wchar_t *title, const wchar_t *filter)
    {
        wchar_t file[MAX_PATH * 4] = L"";
        OPENFILENAMEW o{};
        o.lStructSize = sizeof o;
        o.hwndOwner = GetActiveWindow();
        o.lpstrFilter = filter;
        o.lpstrFile = file;
        o.nMaxFile = static_cast<DWORD>(sizeof file / sizeof file[0]);
        o.lpstrTitle = title;
        o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_EXPLORER;
        return GetOpenFileNameW(&o) ? fs::path(file) : fs::path{};
    }

    // Windows' own window to choose a FOLDER (the modern one, as Explorer), over the game's. An empty path: closed.
    fs::path chooseFolder(const wchar_t *title)
    {
        fs::path out;
        const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        IFileOpenDialog *d = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog,
                                       reinterpret_cast<void **>(&d))))
        {
            DWORD o = 0;
            d->GetOptions(&o);
            d->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
            d->SetTitle(title);
            if (SUCCEEDED(d->Show(GetActiveWindow())))
            {
                IShellItem *it = nullptr;
                if (SUCCEEDED(d->GetResult(&it)))
                {
                    PWSTR p = nullptr;
                    if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)))
                    {
                        out = fs::path(p);
                        CoTaskMemFree(p);
                    }
                    it->Release();
                }
            }
            d->Release();
        }
        if (SUCCEEDED(init))
            CoUninitialize();
        return out;
    }

    // The old version's game folder from the one the player chose: that folder when the game is in it, else the first
    // folder just inside it that holds the game (he chose Downloads, where ShadowOfRome-2.9.5-windows is).
    fs::path oldGameIn(const fs::path &chosen)
    {
        std::error_code ec;
        auto isGame = [&ec](const fs::path &p) {
            return fs::exists(p / "sor.exe", ec) || fs::exists(p / "ShadowOfRome.exe", ec);
        };
        if (isGame(chosen))
            return chosen;
        for (fs::directory_iterator it(chosen, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_directory(ec) && isGame(it->path()))
                return it->path();
        return chosen;
    }

    void oldFolderNow(const fs::path &old)
    {
        int code = 0;
        try
        {
            say(fromOldFolder(old, code));
        }
        catch (...)
        {
            say(kSavesReadOnly);
        }
        sorSalviElenco();
    }

    void pcsx2Now(const fs::path *where, bool mayAsk)
    {
        int code = 0;
        std::string m;
        try
        {
            m = fromPcsx2(where, code);
            if (code == 6 && mayAsk) // none in PCSX2's folders: the player chooses a card
            {
                fs::path card = chooseFile(L"Choose a PCSX2 memory card (in PCSX2: Settings > Memory Cards shows where they are)",
                                           L"PCSX2 memory cards (*.ps2)\0*.ps2;*.mcd;*.bin;_pcsx2_superblock\0All files (*.*)\0*.*\0");
                if (!card.empty())
                {
                    if (lower(u8name(card)) == "_pcsx2_superblock")
                        card = card.parent_path();
                    m = fromPcsx2(&card, code);
                }
            }
        }
        catch (...)
        {
            m = kSavesReadOnly;
        }
        say(m);
        sorSalviElenco();
    }
}

// FROM AN OLD FOLDER: the player chooses the old version's folder in Windows' own window (or the folder it is in); its
// saves take the place of these, which become a copy first.
void sorSalviDaVecchia()
{
    const fs::path folder = chooseFolder(L"Choose the folder of the OLD version of Shadow of Rome: its saves come here");
    if (!folder.empty())
        oldFolderNow(oldGameIn(folder));
}

// FROM PCSX2: the newest Shadow of Rome save of each disc on PCSX2's cards; with no cards there, the player chooses one.
void sorSalviDaPcsx2()
{
    pcsx2Now(nullptr, true);
}

// Tests without a window (SOR_SAVES_TEST, with SOR_SAVES_ROOT): "old=<folder>", "pcsx2" (PCSX2's folders, no window),
// "pcsx2=<card or folder>".
bool sorSalviProvaPcsx2(const std::string &st)
{
    if (st.rfind("old=", 0) == 0)
        oldFolderNow(oldGameIn(fs::u8path(st.substr(4)))); // as the button: the folder, or the game just inside it
    else if (st == "pcsx2")
        pcsx2Now(nullptr, false);
    else if (st.rfind("pcsx2=", 0) == 0)
    {
        const fs::path p = fs::u8path(st.substr(6));
        pcsx2Now(&p, false);
    }
    else
        return false;
    return true;
}

// The copies read again, newest first: how many.
int sorSalviElenco()
{
    try
    {
        g_copies = listCopies();
    }
    catch (...)
    {
        g_copies.clear();
    }
    return static_cast<int>(g_copies.size());
}

// Copy i as the menu shows it: its time ("11 DEC 21:48"), its disc and why ("EUROPEAN - AT PLAY"), its disc.
std::string sorSalviQuando(int i)
{
    return i >= 0 && i < static_cast<int>(g_copies.size()) ? whenText(g_copies[i].stamp) : "NONE YET";
}

std::string sorSalviCosa(int i)
{
    if (i < 0 || i >= static_cast<int>(g_copies.size()))
        return "";
    const Copy &c = g_copies[i];
    return std::string(kDiscs[c.disc].name) + (c.why.empty() ? "" : " - " + c.why);
}

std::string sorSalviDisco(int i)
{
    return i >= 0 && i < static_cast<int>(g_copies.size()) ? kDiscs[g_copies[i].disc].name : "";
}

// COPY NOW: a copy of each disc's saves that changed since its newest copy.
void sorSalviCopiaOra()
{
    try
    {
        int made = 0;
        std::string same;
        for (int d = 0; d < 2; ++d)
        {
            std::string s;
            if (backupSaves(d, "BY HAND", &s))
            {
                ++made;
                pruneCopies(d);
            }
            else if (!s.empty())
                same = s;
        }
        if (made)
            say("COPY MADE - IN THE saves-backup FOLDER, NEXT TO THE GAME");
        else if (!same.empty())
            say("NOTHING NEW TO COPY - THE COPY OF " + whenText(same) + " IS THE SAME");
        else
            say("NO SAVES YET - SAVE IN THE GAME FIRST");
    }
    catch (...)
    {
        say(kSavesReadOnly);
    }
    sorSalviElenco();
}

// PUT BACK copy i (the menu asks for a second press first); the saves of now become a copy before. Returns where that
// copy is in the list after.
int sorSalviRimetti(int i)
{
    if (i < 0 || i >= static_cast<int>(g_copies.size()))
    {
        say("NO COPIES YET - ONE IS MADE AT EVERY START");
        return 0;
    }
    const Copy b = g_copies[i];
    try
    {
        std::error_code ec;
        if (otherGameOpen())
            say("CLOSE THE OTHER GAME WINDOW FIRST - ITS SAVES ARE IN USE");
        else if (!fs::is_directory(b.folder, ec))
            say("THAT COPY IS GONE - CHOOSE ANOTHER");
        else
        {
            backupSaves(b.disc, "BEFORE PUT BACK", nullptr); // the saves of now first; if this fails, nothing is replaced
            replaceSaves(b.folder, discoOf(b.disc));
            say(std::string("THE ") + kDiscs[b.disc].name + " SAVES OF " + whenText(b.stamp) + " ARE BACK - THOSE OF BEFORE ARE A COPY TOO");
        }
    }
    catch (...)
    {
        say(kSavesReadOnly);
    }
    sorSalviElenco();
    for (size_t k = 0; k < g_copies.size(); ++k)
        if (g_copies[k].name == b.name)
            return static_cast<int>(k);
    return 0;
}

// OPEN THE FOLDER: saves-backup in Explorer.
void sorSalviApri()
{
    std::error_code ec;
    fs::create_directories(backupDir(), ec);
    if (std::getenv("SOR_SAVES_TEST"))
        return;
    const std::wstring args = L"\"" + backupDir().wstring() + L"\"";
    if (reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", L"explorer.exe", args.c_str(), nullptr, SW_SHOWNORMAL)) > 32)
        say("THE saves-backup FOLDER IS OPEN");
    else
        say("COULD NOT OPEN THE FOLDER - IT IS saves-backup, NEXT TO THE GAME");
}

// At START: a copy of this disc's saves when they changed, as the launcher at every PLAY. Never stops the game.
void sorSalviAllAvvio()
{
    if (std::getenv("SOR_SETTINGS_TEST") && !std::getenv("SOR_SAVES_ROOT")) // a test of SETTINGS: not the real saves
        return;
    wchar_t p[MAX_PATH * 4];
    const DWORD n = GetModuleFileNameW(nullptr, p, static_cast<DWORD>(sizeof p / sizeof p[0]));
    int d = n && _wcsicmp(fs::path(std::wstring(p, n)).filename().c_str(), L"sor-usa.exe") == 0 ? 1 : 0;
    if (const char *pd = std::getenv("SOR_PLAY_DISC"); pd && (pd[0] == '0' || pd[0] == '1'))
        d = pd[0] - '0'; // sor_disco.cpp: the disc chosen at START, which may be the other program's
    try
    {
        if (backupSaves(d, "AT PLAY", nullptr))
        {
            pruneCopies(d);
            std::printf("[sor] saves: a copy of the %s saves at START\n", kDiscs[d].name);
            std::fflush(stdout);
        }
    }
    catch (...)
    {
    }
}

// Tests without a window (SOR_SAVES_TEST, with SOR_SAVES_ROOT): "copy", "putback<N>" (copy N of the list, at once),
// "start" (the copy at START), "list"; separated by commas. The results go to the log.
void sorSalviProva(const char *steps)
{
    std::istringstream in(steps);
    std::string st;
    while (std::getline(in, st, ','))
    {
        if (st == "copy")
            sorSalviCopiaOra();
        else if (st.rfind("putback", 0) == 0)
        {
            sorSalviElenco();
            sorSalviRimetti(std::atoi(st.c_str() + 7));
        }
        else if (st == "start")
            sorSalviAllAvvio();
        else if (sorSalviProvaPcsx2(st))
        {
        }
        else if (st == "list")
        {
            const int n = sorSalviElenco();
            for (int i = 0; i < n; ++i)
                std::printf("[sor] saves: copy %d: %s (%s, %s)\n", i, g_copies[i].name.c_str(), sorSalviQuando(i).c_str(),
                            sorSalviCosa(i).c_str());
        }
        std::fflush(stdout);
    }
}
