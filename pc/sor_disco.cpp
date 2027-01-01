// The disc choice inside the game (12/12/2026, chat 82): the game started by itself, with no launcher.
//
// Until now ShadowOfRome.exe (the C# launcher, the one file antivirus engines flag) did this at PLAY; this file ports
// Launcher.cs Play(), DiscOf(), ReadDisc(), DiscLang(), SameCode(), IsProgram(), MapEnv() and NextLog() so that a
// double-click on sor.exe (or sor-usa.exe) is enough:
//   1. the disc image saved in launcher.ini (iso=), or Windows' own window to choose it the first time;
//   2. which disc it is, from its SYSTEM.CNF: the European (SLES-52950, sor.exe) or the American (SLUS-20902,
//      sor-usa.exe); anything else gets the launcher's own message;
//   3. the first time with that disc, the game's files are read from the image into disco\ (disco-usa\);
//   4. the settings that only the launcher passed until now: the disc's serial and language, MODS, SAVE TEXTURES,
//      RESHADE, the volumes' first values (the keyboard and controller maps: sor_settings.cpp at START);
//   5. the program of that disc: this one goes on, or the other one is started with the same settings and this closes.
// Started with arguments (by the launcher, or a test), none of this runs: the old way stays as it was.
// Windows code only (windows.h): raylib's header defines the same names, so sor_inizio.cpp only calls these functions.
//
// INSTALL (18/12/2026, chat 94; the European disc only): the start screen's button under the disc copies the European
// disc's archives into a folder the player chooses (sorDiscoInstalla). From then on START plays from that folder,
// with or without the disc image (sorDiscoScegli, playInstalled); without an installation everything stays as above.
// The saves stay in disco\ (sorDiscoCarteInstallato).

#include <windows.h>
#include <bcrypt.h>
#include <commdlg.h>
#include <shlobj.h>   // IProgressDialog: INSTALL's progress window
#include <shobjidl.h> // IFileOpenDialog: INSTALL's window to choose a folder
#include <tlhelp32.h>
#include <io.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{
    struct GameDisc
    {
        const char *serial, *boot, *exe, *disco, *sha1, *name;
    };
    // Launcher.cs GameDiscs, ElfSha1 and UsaElfSha1: keep equal.
    const GameDisc kDiscs[] = {
        {"SLES-52950", "SLES_529.50", "sor.exe", "disco", "e56561c4b73fd6e01f63c1157bb7ce457fdb65d0", "EUROPEAN"},
        {"SLUS-20902", "SLUS_209.02", "sor-usa.exe", "disco-usa", "81f3edb4fa877ce9dedc8d23b20f6a8265c2e055", "AMERICAN"},
    };
    const char *kCodeSha1 = "2f4875d1b072d591578a7b04c980e9aaab8e66e8";    // the European code with the sector lists zeroed
    const char *kRussianSha1 = "75da4e63a96e87ba12b89452a31505bfa550767f"; // the Russian translation of the European disc
    const size_t kListsFrom = 0x45B1A0 - 0x100000 + 0x100, kListsTo = 0x45C7B0 - 0x100000 + 0x100;

    bool g_direct = false; // started with no arguments: the menu chooses the disc
    std::string g_elf, g_iso;
    int g_disc = -1;

    fs::path exePath()
    {
        wchar_t p[MAX_PATH * 4];
        const DWORD n = GetModuleFileNameW(nullptr, p, static_cast<DWORD>(sizeof p / sizeof p[0]));
        return n ? fs::path(std::wstring(p, n)) : fs::path(L"sor.exe");
    }
    fs::path gameDir() { return exePath().parent_path(); }

    std::string utf8(const std::wstring &w)
    {
        if (w.empty())
            return {};
        const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
        std::string s(n, '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
        return s;
    }
    std::wstring wide(const std::string &s)
    {
        if (s.empty())
            return {};
        const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
        std::wstring w(n, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
        return w;
    }
    std::string upper(std::string s)
    {
        for (char &c : s)
            if (c >= 'a' && c <= 'z')
                c = static_cast<char>(c - 'a' + 'A');
        return s;
    }
    std::string trim(const std::string &s)
    {
        size_t a = 0, b = s.size();
        while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n'))
            ++a;
        while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n'))
            --b;
        return s.substr(a, b - a);
    }
    void setEnv(const char *name, const std::string &value)
    {
        const std::string e = std::string(name) + "=" + value;
        _putenv(e.c_str());
        SetEnvironmentVariableA(name, value.c_str());
    }
    void log(const std::string &m)
    {
        std::printf("[sor] disc: %s\n", m.c_str());
        std::fflush(stdout);
    }

    // ---- launcher.ini, as Launcher.cs ReadIni / WriteIni (the file is shared with the launcher while both exist)
    fs::path iniPath()
    {
        if (const char *t = std::getenv("SOR_DISC_INI"); t && *t) // tests: a copy, never his launcher.ini
            return fs::path(wide(t));
        return gameDir() / L"launcher.ini";
    }
    std::vector<std::string> iniLines(const fs::path &p)
    {
        std::vector<std::string> out;
        std::ifstream f(p, std::ios::binary);
        std::string line;
        while (std::getline(f, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            out.push_back(line);
        }
        if (!out.empty() && out[0].rfind("\xEF\xBB\xBF", 0) == 0)
            out[0] = out[0].substr(3);
        return out;
    }
    std::string readIni(const char *key)
    {
        const std::string k = std::string(key) + "=";
        for (const auto &l : iniLines(iniPath()))
            if (l.rfind(k, 0) == 0)
                return trim(l.substr(k.size()));
        return {};
    }
    bool saveSettings(const std::map<std::string,std::string> &changes, const std::string &remove = {})
    {
        const fs::path p = iniPath();
        std::error_code ec;
        if ((fs::exists(p,ec) && !std::ifstream(p,std::ios::binary)) || ec) return false;
        std::string text;
        for (const auto &l : iniLines(p))
            if (!changes.count(l.substr(0,l.find('='))) && (remove.empty() || l.rfind(remove+"=",0)!=0) && trim(l) != "")
                text += l + "\r\n";
        for (const auto &entry : changes) text += entry.first + "=" + entry.second + "\r\n";
        auto tmp = p; tmp += L".writing";
        if (!DeleteFileW(tmp.c_str()) && GetLastError()!=ERROR_FILE_NOT_FOUND) return false;
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f << text;
        f.close();
        if (f && MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        DeleteFileW(tmp.c_str());
        return false;
    }
    void writeIni(const char *key, const std::string *value)
    {
        if (value) saveSettings({{key,*value}});
        else saveSettings({},key);
    }

    // ---- the disc image (ISO9660), as Launcher.cs IsoFiles / IsoDir / ReadAt
    struct Iso
    {
        std::ifstream f;
        uint64_t directoryEnd = 17 * 2048;
        std::map<std::string, std::pair<uint64_t, uint64_t>> files; // "/SYSTEM.CNF" -> (first sector, size)
        std::vector<uint8_t> read(uint64_t pos, size_t n)
        {
            std::vector<uint8_t> b(n);
            f.clear();
            f.seekg(static_cast<std::streamoff>(pos));
            f.read(reinterpret_cast<char *>(b.data()), static_cast<std::streamsize>(n));
            b.resize(static_cast<size_t>(f.gcount()));
            return b;
        }
        static uint32_t u32(const std::vector<uint8_t> &d, size_t o)
        {
            return d[o] | (d[o + 1] << 8) | (d[o + 2] << 16) | (static_cast<uint32_t>(d[o + 3]) << 24);
        }
        void dir(uint64_t lba, uint64_t size, const std::string &prefix, int depth)
        {
            if (depth > 8 || ++directories > 128)
                return;
            directoryEnd = std::max(directoryEnd,lba*2048+size);
            const auto d = read(lba * 2048, static_cast<size_t>(std::min<uint64_t>(size, 1u << 20)));
            size_t i = 0;
            while (i < d.size())
            {
                const int len = d[i];
                if (len == 0)
                {
                    i = (i / 2048 + 1) * 2048;
                    continue;
                }
                if (len < 34 || i + len > d.size() || d[i+32] > len - 33)
                    break;
                const uint64_t elba = u32(d, i + 2), esize = u32(d, i + 10);
                const int flags = d[i + 25], nl = d[i + 32];
                std::string name(reinterpret_cast<const char *>(d.data() + i + 33),
                                 std::min<size_t>(nl, d.size() - i - 33));
                i += len;
                if (nl == 1 && (name[0] == '\0' || name[0] == '\x01'))
                    continue;
                name = upper(name.substr(0, name.find(';')));
                if (name.empty() || name.find("..") != std::string::npos || name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") != std::string::npos) continue;
                name = prefix + "/" + name;
                if (flags & 2)
                    dir(elba, esize, name, depth + 1);
                else
                    files[name] = {elba, esize};
            }
        }
        int directories = 0;
        // "" when the image could be listed; otherwise what to tell the player
        std::string open(const std::string &path)
        {
            f.open(fs::path(wide(path)), std::ios::binary);
            if (!f)
                return "COULD NOT READ THE DISC - CLOSE PROGRAMS THAT USE IT, OR COPY THE .ISO TO THIS PC AND RETRY";
            const auto pvd = read(16 * 2048ull, 2048);
            if (pvd.size() < 2048 || pvd[1] != 'C' || pvd[2] != 'D' || pvd[3] != '0' || pvd[4] != '0' || pvd[5] != '1')
                return "THIS FILE IS NOT A DISC IMAGE OR IS DAMAGED - CHOOSE YOUR SHADOW OF ROME .ISO";
            dir(u32(pvd, 156 + 2), u32(pvd, 156 + 10), "", 0);
            return {};
        }
        std::vector<uint8_t> file(const std::string &name)
        {
            const auto &e = files.at(name);
            return read(e.first * 2048, static_cast<size_t>(e.second));
        }
    };

    std::string sha1(const std::vector<uint8_t> &data)
    {
        BCRYPT_ALG_HANDLE alg = nullptr;
        BCRYPT_HASH_HANDLE h = nullptr;
        unsigned char out[20] = {};
        if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA1_ALGORITHM, nullptr, 0) != 0)
            return {};
        if (BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) == 0)
        {
            BCryptHashData(h, const_cast<PUCHAR>(data.data()), static_cast<ULONG>(data.size()), 0);
            BCryptFinishHash(h, out, sizeof out, 0);
            BCryptDestroyHash(h);
        }
        BCryptCloseAlgorithmProvider(alg, 0);
        char hex[41];
        for (int i = 0; i < 20; ++i)
            std::snprintf(hex + i * 2, 3, "%02x", out[i]);
        return std::string(hex, 40);
    }

    // Which known disc an image is (Launcher.cs DiscOf): "" and its index, or the message.
    std::string discOf(Iso &iso, int &found)
    {
        found = -1;
        if (!iso.files.count("/SYSTEM.CNF"))
            return "THIS IS NOT A PLAYSTATION 2 GAME DISC - CHOOSE YOUR SHADOW OF ROME .ISO";
        auto cnfBytes = iso.file("/SYSTEM.CNF");
        if (cnfBytes.size() > 4096)
            cnfBytes.resize(4096);
        std::istringstream cnf(std::string(cnfBytes.begin(), cnfBytes.end()));
        std::string line, boot;
        while (std::getline(cnf, line))
        {
            const std::string l = trim(line);
            if (upper(l).rfind("BOOT2", 0) != 0)
                continue;
            const size_t eq = l.find('=');
            if (eq == std::string::npos)
                continue;
            boot = trim(l.substr(eq + 1)); // cdrom0:\SLUS_209.02;1
            const size_t slash = boot.find_last_of("\\/:");
            if (slash != std::string::npos)
                boot = boot.substr(slash + 1);
            boot = upper(boot.substr(0, boot.find(';')));
        }
        for (int i = 0; i < 2; ++i)
            if (boot == kDiscs[i].boot)
            {
                found = i;
                return {};
            }
        if (boot.empty())
            return "THIS IS NOT A PLAYSTATION 2 GAME DISC - CHOOSE YOUR SHADOW OF ROME .ISO";
        std::string serial;
        for (char c : boot)
            if (c != '.')
                serial += c == '_' ? '-' : c;
        return "THIS DISC IS " + serial + " - ONLY THE EUROPEAN (SLES-52950) AND AMERICAN (SLUS-20902) SHADOW OF ROME WORK";
    }

    // A Windows 64-bit program (Launcher.cs IsProgram): checked before starting it, so a damaged file gets our message.
    bool isProgram(const fs::path &p)
    {
        std::ifstream f(p, std::ios::binary);
        unsigned char h[64] = {};
        if (!f.read(reinterpret_cast<char *>(h), 64) || h[0] != 'M' || h[1] != 'Z')
            return false;
        const int32_t pe = h[0x3c] | (h[0x3d] << 8) | (h[0x3e] << 16) | (h[0x3f] << 24);
        unsigned char q[6] = {};
        f.seekg(pe);
        return pe > 0 && f.read(reinterpret_cast<char *>(q), 6) && q[0] == 'P' && q[1] == 'E' && q[2] == 0 && q[3] == 0 &&
               (q[4] | (q[5] << 8)) == 0x8664;
    }

    // disco\ beside the game (the package), or ..\disco when the game was built from the sources (Launcher.cs DiscoOf)
    fs::path discoOf(int d)
    {
        const fs::path elfName = fs::path(std::string(kDiscs[d].boot) + ".pc");
        const fs::path up = (gameDir() / L".." / kDiscs[d].disco).lexically_normal();
        return fs::exists(up / elfName) ? up : gameDir() / kDiscs[d].disco;
    }

    // The first time with a disc: its files into disco\ (Launcher.cs ReadDisc). "" when done.
    std::string prepareElf(Iso &iso, int d, std::vector<uint8_t> &elf)
    {
        const GameDisc &r = kDiscs[d];
        const std::string boot = std::string("/") + r.boot;
        if (!iso.files.count(boot))
            return std::string("THIS IS NOT THE ") + r.name + " DISC (" + r.serial + ") - CHOOSE YOUR SHADOW OF ROME .ISO AGAIN";
        if (iso.files.at(boot).second > 64u << 20) return "CHECK YOUR DISC IMAGE";
        elf = iso.file(boot);
        const std::string sha = sha1(elf);
        bool same = sha == r.sha1;
        if (!same && d == 0 && elf.size() > kListsTo)
        {   // the European disc's translations: same code, other sector lists
            auto c = elf;
            std::memset(c.data() + kListsFrom, 0, kListsTo - kListsFrom);
            same = sha1(c) == kCodeSha1;
        }
        if (!same)
            return std::string("THIS DISC'S GAME IS A DIFFERENT VERSION OF ") + r.serial + " - ONLY THE DISCS THE PORT WAS MADE ON WORK";
        // the empty segment past the PS2's 32 MB turned off (PT_NULL), as strumenti/elf_per_pc.py does
        const uint32_t phoff = Iso::u32(elf, 0x1c);
        const int phentsize = elf[0x2a] | (elf[0x2b] << 8), phnum = elf[0x2c] | (elf[0x2d] << 8);
        for (int i = 0; i < phnum; ++i)
        {
            const size_t o = phoff + static_cast<size_t>(i) * phentsize;
            const uint32_t type = Iso::u32(elf, o), vaddr = Iso::u32(elf, o + 8);
            const uint32_t filesz = Iso::u32(elf, o + 16), memsz = Iso::u32(elf, o + 20);
            if (type == 1 && filesz == 0 && static_cast<uint64_t>(vaddr) + memsz > 0x2000000ull)
                std::memset(elf.data() + o, 0, 4);
        }
        return {};
    }
    std::string readDisc(Iso &iso, const fs::path &disco, int d)
    {
        const auto &r = kDiscs[d];
        std::vector<uint8_t> elf;
        auto error = prepareElf(iso, d, elf);
        if (!error.empty()) return error;
        std::error_code ec;
        fs::create_directories(disco / L"MODULES", ec);
        auto save = [](const fs::path &p, const std::vector<uint8_t> &b)
        {
            std::ofstream f(p, std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char *>(b.data()), static_cast<std::streamsize>(b.size()));
            return static_cast<bool>(f);
        };
        for (const auto &kv : iso.files)
        {
            fs::path dest;
            if (kv.first == "/SYSTEM.CNF")
                dest = disco / L"SYSTEM.CNF";
            else if (kv.first.rfind("/MODULES/", 0) == 0)
                dest = disco / L"MODULES" / kv.first.substr(9);
            if (!dest.empty() && !save(dest, iso.file(kv.first)))
                return "COULD NOT WRITE THE GAME'S FILES - MOVE THE GAME TO A FOLDER YOU CAN WRITE IN, LIKE DOCUMENTS";
        }
        const fs::path pc = disco / (std::string(r.boot) + ".pc");
        fs::path tmp = pc;
        tmp += L".part";
        if (!save(tmp, elf))
            return "COULD NOT WRITE THE GAME'S FILES - MOVE THE GAME TO A FOLDER YOU CAN WRITE IN, LIKE DOCUMENTS";
        fs::remove(pc, ec);
        fs::rename(tmp, pc, ec);
        if (ec)
            return "COULD NOT WRITE THE GAME'S FILES - MOVE THE GAME TO A FOLDER YOU CAN WRITE IN, LIKE DOCUMENTS";
        return {};
    }

    // The game's volumes, the first time (Launcher.cs EnsureGameVols): 3 and 3 (5 until 2.9.5; the author, 25/12/2026) when settings.ini has none yet.
    void ensureGameVols()
    {
        if (std::getenv("SOR_DISC_INI"))
            return; // a test: his settings.ini stays as it is
        const fs::path p = gameDir() / L"settings.ini";
        bool b = false, e = false;
        auto lines = iniLines(p);
        for (const auto &l : lines)
        {
            if (l.rfind("bgm=", 0) == 0)
                b = true;
            else if (l.rfind("se=", 0) == 0)
                e = true;
        }
        if (b && e)
            return;
        std::string text;
        for (const auto &l : lines)
            if (l.rfind("bgm=", 0) != 0 && l.rfind("se=", 0) != 0)
                text += l + "\r\n";
        text += "bgm=3\r\nse=3\r\n";
        std::ofstream f(p, std::ios::binary | std::ios::trunc);
        f << text;
    }

    // An old ReShade copy named dxgi.dll that the launcher put there (Launcher.cs RemoveOldReshadeCopy).
    void removeOldReshadeCopy()
    {
        const fs::path rs = gameDir() / L"ReShade64.dll", dx = gameDir() / L"dxgi.dll";
        std::error_code ec;
        if (!fs::exists(rs, ec) || !fs::exists(dx, ec) || fs::file_size(rs, ec) != fs::file_size(dx, ec))
            return;
        std::ifstream a(rs, std::ios::binary), b(dx, std::ios::binary);
        std::string x((std::istreambuf_iterator<char>(a)), {}), y((std::istreambuf_iterator<char>(b)), {});
        a.close();
        b.close();
        if (x == y)
        {
            SetFileAttributesW(dx.c_str(), FILE_ATTRIBUTE_NORMAL);
            fs::remove(dx, ec);
            log(ec ? "the old ReShade copy dxgi.dll could not be removed" : "the old ReShade copy dxgi.dll removed");
        }
    }

    fs::path chooseIso(const wchar_t *title = nullptr)
    {
        wchar_t file[MAX_PATH * 4] = L"";
        OPENFILENAMEW o{};
        o.lStructSize = sizeof o;
        o.hwndOwner = GetActiveWindow();
        o.lpstrFilter = L"Disc image (*.iso)\0*.iso\0All files\0*.*\0";
        o.lpstrFile = file;
        o.nMaxFile = static_cast<DWORD>(sizeof file / sizeof file[0]);
        o.lpstrTitle = title ? title : L"Choose your Shadow of Rome disc image (European SLES-52950 or American SLUS-20902)";
        o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_EXPLORER;
        return GetOpenFileNameW(&o) ? fs::path(file) : fs::path{};
    }

    // The Windows user name out of a log (Launcher.cs Scrub): the home folder becomes %USERPROFILE%, and
    // \Users\<name>\ (or /) \Users\<user>\, so a log a player attaches by hand does not hold his name.
    std::string scrubUser(std::string t)
    {
        auto lower = [](std::string x) { for (auto &c : x) c = (char)std::tolower((unsigned char)c); return x; };
        auto replaceAll = [&](const std::string &what, const std::string &with, bool userTail) {
            if (what.size() < 2) return;
            const std::string lw = lower(what);
            std::string lt = lower(t);
            size_t at = 0;
            while ((at = lt.find(lw, at)) != std::string::npos)
            {
                const size_t end = at + what.size();
                if (userTail && end < t.size() && !std::strchr("\\/\" \t\r\n", t[end])) { at = end; continue; }
                t.replace(at, what.size(), with);
                lt.replace(at, what.size(), lower(with));
                at += with.size();
            }
        };
        wchar_t buf[MAX_PATH];
        DWORD n = GetEnvironmentVariableW(L"USERPROFILE", buf, MAX_PATH);
        if (n > 3 && n < MAX_PATH) replaceAll(utf8(buf), "%USERPROFILE%", false);
        n = GetEnvironmentVariableW(L"USERNAME", buf, MAX_PATH);
        if (n > 0 && n < MAX_PATH)
        {
            const std::string user = utf8(buf);
            replaceAll("\\Users\\" + user, "\\Users\\<user>", true);
            replaceAll("/Users/" + user, "/Users/<user>", true);
        }
        return t;
    }

    // logs\run-1.txt is the newest run, up to run-5 (Launcher.cs NextLog); the older ones lose the user name first
    // (Launcher.cs ScrubLogs). Each log is opened alone (no sharing): one a game is still writing (another game
    // window's) cannot be opened and stays as it is.
    std::string nextLog()
    {
        const fs::path dir = gameDir() / L"logs";
        std::error_code ec;
        fs::create_directories(dir, ec);
        for (int n = 1; n <= 5; ++n)
        {
            const fs::path f = dir / (L"run-" + std::to_wstring(n) + L".txt");
            HANDLE h = CreateFileW(f.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
            if (h == INVALID_HANDLE_VALUE)
                continue; // missing, or in use
            LARGE_INTEGER size{};
            std::string t;
            DWORD got = 0;
            if (GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart < (64LL << 20))
            {
                t.resize((size_t)size.QuadPart);
                if (!ReadFile(h, t.data(), (DWORD)t.size(), &got, nullptr))
                    got = 0;
                t.resize(got);
            }
            const std::string u = scrubUser(t);
            DWORD put = 0;
            if (got > 0 && u != t && SetFilePointer(h, 0, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
                WriteFile(h, u.data(), (DWORD)u.size(), &put, nullptr) && put == u.size())
                SetEndOfFile(h);
            CloseHandle(h);
        }
        auto F = [&](int n) { return dir / (L"run-" + std::to_wstring(n) + L".txt"); };
        fs::remove(F(5), ec);
        for (int n = 4; n >= 1; --n)
            if (fs::exists(F(n), ec))
                fs::rename(F(n), F(n + 1), ec);
        return utf8(F(1).wstring());
    }

    // This disc's program (sor.exe or sor-usa.exe beside this one, Launcher.cs Play()): "" or what to tell the player.
    std::string programProblem(const GameDisc &r)
    {
        std::error_code ec;
        const fs::path exe = gameDir() / r.exe;
        const std::string exeName = upper(r.exe);
        if (!fs::exists(exe, ec))
            return "THE GAME FILE (" + exeName + ") IS MISSING - DOWNLOAD AND UNZIP THE PACKAGE AGAIN";
        if (!isProgram(exe))
            return "THE GAME FILE (" + exeName + ") IS DAMAGED - DOWNLOAD AND UNZIP THE PACKAGE AGAIN";
        return {};
    }

    // What the launcher passed at PLAY and SETTINGS does not (yet): Launcher.cs Play(). Then the game file and the disc
    // image for main_sor.cpp (or for the other program). 0 = play in this program, 1 = the other disc's program.
    int startDisc(int d, const fs::path &elf, const std::string &iso, const std::string &lang)
    {
        const GameDisc &r = kDiscs[d];
        setEnv("SORGS_SERIAL", r.serial);
        setEnv("SORGS_LANG", lang);
        if (const char *f = std::getenv("SOR_FINESTRA"); !f || std::strcmp(f, "0") != 0)
            setEnv("SOR_FINESTRA", "1");
        const bool mods = readIni("mods") != "0", texdump = readIni("texdump") == "1", reshade = readIni("reshade") == "1";
        setEnv("SORGS_MODS", mods ? "1" : "0");
        setEnv("SORGS_TEXDUMP", texdump ? "1" : "0");
        setEnv("SOR_RESHADE", reshade ? "1" : "0");
        if (!reshade)
            setEnv("DISABLE_VK_LAYER_reshade_1", "1");
        removeOldReshadeCopy();
        ensureGameVols();
        setEnv("SOR_PLAY_DISC", std::to_string(d)); // sorSalviAllAvvio: the copy of the saves of the disc played
        log(std::string("settings: mods ") + (mods ? "on" : "off") + ", save textures " + (texdump ? "on" : "off") + ", reshade " +
            (reshade ? "on" : "off") + ", language " + (lang.empty() ? "as the disc" : lang) + " (the keys go with SETTINGS at START)");

        g_disc = d;
        g_elf = utf8(elf.wstring());
        g_iso = iso;
        const bool here = _wcsicmp(exePath().filename().c_str(), wide(r.exe).c_str()) == 0;
        return here ? 0 : 1;
    }

    // ---- The European disc installed on the PC (INSTALL). Its folder holds the disc's three archives as they are
    // (IMAGE0/1/2.IMG, 4.6 GB), sor-eu.index (the disc's first 292 sectors: its volume descriptors and directories)
    // and the files the game reads by name, as in disco\ (SYSTEM.CNF, MODULES, SLES_529.50.pc). The game is given
    // SLES_529.50.pc and sor-eu.index as its disc image: the runtime reads the sectors from the archives (sor_hle.cpp
    // sorLocalEU, sor_installed_eu.h). Only the original European disc: a translation of it (the Russian disc) has
    // other first sectors, so it keeps playing from its image.
    const wchar_t *const kIndexName = L"sor-eu.index";
    const size_t kIndexBytes = 292 * 2048;
    const char *const kIndexSha1 = "29792df000d065b4ddeb40f5ccb61bf80e28a2d2"; // SLES-52950's first 292 sectors
    const uint64_t kImageBytesEU = 4693753856ull;                               // the whole European disc image
    const uint64_t kArchiveBytes[3] = {1258616832ull, 1469313024ull, 1906769920ull}; // IMAGE0, IMAGE1, IMAGE2

    bool g_choosing = false; // INSERT DISC / CHANGE DISC is choosing a disc: its window, not the installed disc

    // A complete installation in dir (the sizes the copy was checked with).
    bool readyEU(const fs::path &dir)
    {
        if (dir.empty() || !dir.is_absolute())
            return false;
        std::error_code e;
        return fs::file_size(dir / kIndexName, e) == kIndexBytes && fs::file_size(dir / L"SLES_529.50.pc", e) == 45579696u &&
               fs::file_size(dir / L"IMAGE0.IMG", e) == kArchiveBytes[0] && fs::file_size(dir / L"IMAGE1.IMG", e) == kArchiveBytes[1] &&
               fs::file_size(dir / L"IMAGE2.IMG", e) == kArchiveBytes[2] && fs::is_regular_file(dir / L"SYSTEM.CNF", e) &&
               fs::is_regular_file(dir / L"MODULES" / L"CMS_IOP.IRX", e);
    }

    // The installation launcher.ini points to (installed_eu=), when it is complete; empty otherwise.
    fs::path installedEU()
    {
        const fs::path dir(wide(readIni("installed_eu")));
        return readyEU(dir) ? dir : fs::path{};
    }

    // The original European disc image: its size and its first 292 sectors (into *index: the installed index).
    bool originalEU(const std::string &iso, std::vector<uint8_t> *index = nullptr)
    {
        std::error_code ec;
        const fs::path p(wide(iso));
        if (iso.empty() || fs::file_size(p, ec) != kImageBytesEU || ec)
            return false;
        std::vector<uint8_t> b(kIndexBytes);
        std::ifstream f(p, std::ios::binary);
        if (!f.read(reinterpret_cast<char *>(b.data()), static_cast<std::streamsize>(b.size())) || sha1(b) != kIndexSha1)
            return false;
        if (index)
            *index = std::move(b);
        return true;
    }

    // START with the European disc installed: its folder's files, no disc image.
    int playInstalled(const fs::path &dir, std::string &msg)
    {
        const GameDisc &r = kDiscs[0];
        const std::string serial = r.serial;
        writeIni("serial", &serial);
        msg = programProblem(r);
        if (!msg.empty())
        {
            log(msg);
            return -1;
        }
        log("the EUROPEAN disc (SLES-52950), installed in " + utf8(dir.wstring()) + ": no disc image needed");
        return startDisc(0, dir / L"SLES_529.50.pc", utf8((dir / kIndexName).wstring()), "");
    }

    std::wstring dataText(const wchar_t *key, const wchar_t *fallback)
    {
        wchar_t value[512];
        auto n = GetEnvironmentVariableW(key,value,512);
        return n && n < 512 ? value : fallback;
    }
    // INSTALL's folder and progress dialogs. The C# launcher provides the translated labels.
    struct InstallWindows
    {
        HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        IProgressDialog *progress = nullptr;
        ~InstallWindows()
        {
            if (progress)
            {
                progress->StopProgressDialog();
                progress->Release();
            }
            if (SUCCEEDED(com))
                CoUninitialize();
        }
        fs::path chooseFolder()
        {
            IFileOpenDialog *dlg = nullptr;
            if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))))
                return {};
            dlg->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR | FOS_PATHMUSTEXIST);
            dlg->SetTitle(dataText(L"SOR_DATA_FOLDER_TITLE",L"Choose a folder for the game (4.8 GB free)").c_str());
            dlg->SetOkButtonLabel(dataText(L"SOR_DATA_HERE",L"Install here").c_str());
            IShellItem *item = nullptr;
            fs::path result;
            if (SUCCEEDED(dlg->Show(GetActiveWindow())) && SUCCEEDED(dlg->GetResult(&item)))
            {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
                {
                    result = path;
                    CoTaskMemFree(path);
                }
                item->Release();
            }
            dlg->Release();
            return result;
        }
        bool showProgress()
        {
            if (FAILED(CoCreateInstance(CLSID_ProgressDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IProgressDialog,
                                        reinterpret_cast<void **>(&progress))))
            {
                progress = nullptr;
                return false;
            }
            progress->SetTitle(L"Shadow of Rome");
            return SUCCEEDED(progress->StartProgressDialog(GetActiveWindow(), nullptr, PROGDLG_MODAL | PROGDLG_NORMAL, nullptr));
        }
        bool cancelled() { return progress && progress->HasUserCancelled(); }
        void line(const wchar_t *text)
        {
            if (progress)
                progress->SetLine(1, text, FALSE, nullptr);
        }
        // The progress, and the game window's messages: without them Windows marks it "Not responding" during the copy.
        void step(uint64_t done, uint64_t total)
        {
            if (!progress)
                return;
            progress->SetProgress64(done, total);
            MSG m;
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&m);
                DispatchMessageW(&m);
            }
        }
    };
}

#include "sor_import.inc"

// main_sor.cpp, before anything else: with no arguments the game was started by itself (a double-click), so it opens
// its window, keeps its run log as the launcher did and lets the start screen choose the disc.
void sorDiscoDiretto()
{
    g_direct = true;
    // The first start without the launcher: launcher.ini with the launcher's starting keys only (Launcher.cs FirstStartIni's
    // key_ lines, then the author's of 18/12/2026: right click locks on = sor_settings.cpp kFirstKeys: keep equal). Its other first choices are NOT copied: the game's own
    // defaults stay, as before 13/12/2026 (FirstStartIni has osd=1; the game's default is OSD off, the author's plan
    // for report 2).
    if (!std::getenv("SOR_DISC_INI") && !std::getenv("SOR_SETTINGS_TEST"))
    {
        const fs::path ini = gameDir() / L"launcher.ini";
        std::error_code ec;
        if (!fs::exists(ini, ec))
        {
            static const char *const kFirstStart[] = {"key_circle=F", "key_square=Q", "key_triangle=SPACE", "key_l1=E", "key_r1=MOUSE_RIGHT", "key_r2=LEFT_CONTROL"};
            std::string text;
            for (const char *l : kFirstStart)
                text += std::string(l) + "\r\n";
            std::ofstream f(ini, std::ios::binary);
            f << text;
        }
    }
    if (const char *f = std::getenv("SOR_FINESTRA"); !f || !*f) // tests set 0: the hidden window
        setEnv("SOR_FINESTRA", "1");
    if (const char *e = std::getenv("SOR_START_SCREEN"); !e || !*e)
        setEnv("SOR_START_SCREEN", "1");
    if (const char *l = std::getenv("SOR_LOG"); !l || !*l)
    {
        const std::string log = nextLog();
        if (!log.empty())
            setEnv("SOR_LOG", log);
    }
}
bool sorDiscoEDiretto() { return g_direct; }

// The character on this keyboard's key at a place (scancode), for the KEYBOARD page (Launcher.cs KeyLabel); 0 = none.
unsigned sorCarattereTasto(int scan)
{
    const UINT vk = MapVirtualKeyW(static_cast<UINT>(scan), 1); // MAPVK_VSC_TO_VK
    return vk ? (MapVirtualKeyW(vk, 2) & 0x7FFFFFFFu) : 0u;   // MAPVK_VK_TO_CHAR (the top bit marks an accent key)
}
const char *sorDiscoElf() { return g_elf.c_str(); }
const char *sorDiscoIso() { return g_iso.c_str(); }
// main_sor.cpp, when the European disc plays from its installed folder: its memory cards are disco\mc0 and mc1, as
// with the disc image (the saves made before INSTALL; sor_azioni.cpp copies and restores them there).
std::string sorDiscoCarteInstallato() { return utf8((discoOf(kBuildDisc) / L"mc0").wstring()); }

// At START, before SETTINGS' choices go into the environment: the disc, its files and the launcher's other settings.
// Returns 0 = play in this program, 1 = the other disc's program must start (sorDiscoPassa), -1 = msg says why not.
int sorDiscoScegli(std::string &msg)
{
    msg.clear();
    auto active = activeTag();
    if (!g_choosing && !active.empty()) return playData(active,msg);
    std::string iso = g_choosing ? "" : readIni("iso");
    if (const char *t = std::getenv("SOR_DISC_TEST_ISO"); t) // tests: the image without the window
        iso = t;
    std::error_code ec;
    // The European disc installed (INSTALL) and in: played from its folder, with its image or without it (moved,
    // deleted, on a disk not plugged in). Not while INSERT DISC / CHANGE DISC is choosing a disc.
    const fs::path installed = readIni("data_active").empty() ? installedEU() : fs::path{};
    if (!g_choosing && !installed.empty() && readIni("serial") == kDiscs[0].serial &&
        (iso.empty() || !fs::exists(fs::path(wide(iso)), ec) || originalEU(iso)))
        return playInstalled(installed, msg);
    if (iso.empty() || !fs::exists(fs::path(wide(iso)), ec))
    {
        log(iso.empty() ? "no disc image saved yet: the window to choose it" : "the saved disc image is not there: the window to choose it");
        const fs::path chosen = chooseIso();
        if (chosen.empty())
        {
            msg = "THE GAME NEEDS YOUR OWN COPY OF THE DISC";
            log("no disc image chosen");
            return -1;
        }
        iso = utf8(chosen.wstring());
    }
    Iso image;
    msg = image.open(iso);
    int d = -1;
    if (msg.empty())
        msg = discOf(image, d);
    if (!msg.empty())
    {
        log("refused: " + msg);
        if (!g_choosing) writeIni("iso", nullptr); // the next START asks again
        return -1;
    }
    const GameDisc &r = kDiscs[d];
    log(std::string("the ") + r.name + " disc (" + r.serial + ")");
    const std::string serialSaved = r.serial;
    if (!g_choosing && d == 0 && !installed.empty() && originalEU(iso))
    {   // the European disc chosen again while it is installed: the installed files, its image remembered
        writeIni("iso", &iso);
        return playInstalled(installed, msg);
    }
    msg = programProblem(r);
    if (!msg.empty())
    {
        log(msg);
        return -1;
    }
    const fs::path disco = discoOf(d);
    const fs::path elf = disco / (std::string(r.boot) + ".pc");
    // Which image the files came from: the Russian disc has the European serial, so the serial alone let the
    // European disc start on the Russian disc's files (black screen at NEW GAME, 15/12/2026). Another image, or
    // no note yet (folders before 2.9.6), reads them again.
    const fs::path from = disco / L"read-from.txt";
    const std::string stamp = iso + "|" + std::to_string(fs::file_size(fs::path(wide(iso)), ec));
    std::string had;
    {
        std::ifstream f(from, std::ios::binary);
        std::getline(f, had);
    }
    if (!fs::exists(elf, ec) || had != stamp)
    {
        log(fs::exists(elf, ec) ? "another disc image than last time: reading the game's files again"
                                : "reading the game's files from the disc image (only the first time)");
        msg = readDisc(image, disco, d);
        if (!msg.empty())
        {
            log("refused: " + msg);
            return -1;
        }
        std::ofstream(from, std::ios::binary | std::ios::trunc) << stamp << "\n";
        log("the game's files are ready in " + utf8(disco.filename().wstring()));
    }
    std::map<std::string,std::string> changes{{"iso",iso},{"serial",serialSaved}};
    if (g_choosing) {
        const auto id = sha1(image.file(std::string("/")+r.boot));
        const std::string tag = d ? "USA" : id == kRussianSha1 ? "RU" : "EU";
        const std::string mode = usableImport(tag) ? tag : "disc";
        changes["data_active"] = mode;
        if (mode == "disc" && !std::getenv("SOR_DISC_TEST_ISO") &&
            MessageBoxW(GetActiveWindow(),L"Import this disc to play without the ISO?\nChoose No to keep playing from the ISO.",L"Shadow of Rome",MB_YESNO | MB_ICONQUESTION) == IDYES) {
            if (runData("--data-import",msg,iso)) return -1;
            g_disc = d;
            return 0;
        }
    }
    if (!saveSettings(changes)) { msg="CANNOT SAVE SETTINGS - CHECK THE GAME FOLDER"; return -1; }

    std::string lang;
    if (d == 0 && image.files.count(std::string("/") + r.boot) && sha1(image.file(std::string("/") + r.boot)) == kRussianSha1)
        lang = "ru";
    return startDisc(d, elf, iso, lang);
}

// For sor_mods.cpp (raylib's side, no windows.h): the game's folder, launcher.ini, this program's disc, a folder shown.
std::string sorCartellaGioco() { return utf8(gameDir().wstring()); }
std::string sorDiscoIni(const char *key) { return readIni(key); }
// The main menu's INSERT DISC / CHANGE DISC (sor_inizio.cpp): the window to choose the image, then the same checks
// and first reading as START. Cancelled or refused, the disc inserted before stays. The disc (0 European, 1 American),
// or -1 with msg saying why.
int sorDiscoInserisci(std::string &msg)
{

    g_choosing = true;        // and not the installed disc
    const int r = sorDiscoScegli(msg);
    g_choosing = false;

    log(r < 0 ? "INSERT DISC: no new disc" : std::string("INSERT DISC: the ") + kDiscs[g_disc].name + " disc inserted");
    return r < 0 ? -1 : g_disc;
}
// For the main menu: "EUROPEAN DISC" or "AMERICAN DISC" when a disc is inserted (saved, and its image still there),
// "" when not. The Russian disc has the European serial, so it shows as European. The European disc installed and in
// (as sorDiscoScegli plays it): "EUROPEAN DISC - INSTALLED", with its image or without.
std::string sorDiscoInserito()
{
    auto tag = activeTag();
    if (!tag.empty()) return std::string(kDiscs[region(tag)].name) + (usableImport(tag) ? " DISC - INSTALLED" : " DISC - CHECK FILES");
    const std::string iso = readIni("iso"), serial = readIni("serial");
    std::error_code ec;
    const bool there = !iso.empty() && fs::exists(fs::path(wide(iso)), ec);
    if (readIni("data_active").empty() && serial == kDiscs[0].serial && !installedEU().empty() && (!there || originalEU(iso)))
        return "EUROPEAN DISC - INSTALLED";
    if (!there)
        return {};
    for (const auto &k : kDiscs)
        if (serial == k.serial)
            return std::string(k.name) + " DISC";
    return {};
}
const char *sorDiscoMio() { return _wcsicmp(exePath().filename().c_str(), L"sor-usa.exe") == 0 ? "SLUS-20902" : "SLES-52950"; }
void sorApriCartella(const std::string &folder)
{
    if (std::getenv("SOR_MODS_TEST")) // tests: no window
        return;
    std::wstring cl = L"explorer.exe \"" + wide(folder) + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(nullptr, cl.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
    {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}

// The other disc's program, started with the settings now in the environment and no start screen of its own.
bool sorDiscoPassa(std::string &msg)
{
    const GameDisc &r = kDiscs[g_disc];
    const fs::path exe = gameDir() / r.exe;
    setEnv("SOR_START_SCREEN", "0");
    // This program's own log, logs\run-1.txt after a double-click (main_sor.cpp: stdout freopen'd on it, stderr dup'd
    // on it), is closed while the logs turn: Windows does not rename an open file, so it could not become run-2 and the
    // other program got the same run-1.txt and wrote over it (found 15/12/2026). It goes on, appended, as run-2.txt.
    const char *own = std::getenv("SOR_LOG");
    const bool ownIsRun1 = own && *own && own == utf8((gameDir() / L"logs" / L"run-1.txt").wstring());
    if (ownIsRun1)
    {
        std::fflush(stdout);
        std::fflush(stderr);
        if (std::freopen("NUL", "w", stdout))
            _dup2(_fileno(stdout), _fileno(stderr));
    }
    const std::string log2 = nextLog(); // its own run log; this program's becomes run-2
    if (ownIsRun1 && std::freopen(utf8((gameDir() / L"logs" / L"run-2.txt").wstring()).c_str(), "a", stdout))
    {
        std::setvbuf(stdout, nullptr, _IONBF, 0);
        _dup2(_fileno(stdout), _fileno(stderr));
        std::setvbuf(stderr, nullptr, _IONBF, 0);
    }
    if (!log2.empty())
        setEnv("SOR_LOG", log2);
    std::wstring cl = L"\"" + exe.wstring() + L"\" \"" + wide(g_elf) + L"\" \"" + wide(g_iso) + L"\" 0";
    if (std::getenv("SOR_DISC_TEST_SECONDS")) // tests: the other program stops by itself
        cl = L"\"" + exe.wstring() + L"\" \"" + wide(g_elf) + L"\" \"" + wide(g_iso) + L"\" " + wide(std::getenv("SOR_DISC_TEST_SECONDS"));
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    const std::wstring folder = gameDir().wstring();
    if (!CreateProcessW(nullptr, cl.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.c_str(), &si, &pi))
    {
        msg = "COULD NOT START THE GAME - CHECK YOUR ANTIVIRUS OR DOWNLOAD THE PACKAGE AGAIN";
        log(std::string("could not start ") + r.exe);
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    log(std::string("started ") + r.exe + " for the " + r.name + " disc; this program closes");
    return true;
}
