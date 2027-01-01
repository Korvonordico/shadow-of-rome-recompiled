// MODS inside the game (12/12/2026, chat 82): the launcher's MODS page without the launcher.
//
// The menu's MODS opens the settings page with one section, MODS (pc/sor_settings.cpp): TEXTURE MODS, RESHADE and
// SAVE TEXTURES are rows with values (launcher.ini mods=, reshade=, texdump=, as the launcher); MODS FOLDER and
// CUSTOM KIT are actions, here. This file ports from Launcher.cs:
//   - MODS FOLDER: MakePackFolders (the packs' folders and their README, only where the private texture-list.tsv is),
//     SortDumps (the saved textures copied by kind into dumps-sorted), then Windows' folder window;
//   - CUSTOM KIT: class Kit (Run: the kit of pictures 4 times bigger, sorted by kind, the HUD cut into pieces, and the
//     pack replacements\0-kit made from what the player drew; BeforePlay: packed again at START when a drawing is
//     newer than the pack).
// The pictures go through raylib's PNG reader and writer in memory (no window needed), the files through
// std::filesystem with UTF-8 paths. The kit runs on its own thread, so the page keeps drawing while it works.
// Tests (SOR_MODS_TEST, from sorSettingsEarly): "kit", "folder", "start", separated by commas; SOR_MODS_TEXTURES=<the
// folder holding textures\<serial>> works on a copy. The results go to the log.

#include "raylib.h"
#include "sor_lettere_dati.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

namespace fs = std::filesystem;

std::string sorCartellaGioco();              // sor_disco.cpp: the game's folder, UTF-8
std::string sorDiscoIni(const char *key);    // sor_disco.cpp: launcher.ini's value (SOR_DISC_INI in tests)
const char *sorDiscoMio();                   // sor_disco.cpp: this program's disc serial
void sorApriCartella(const std::string &f);  // sor_disco.cpp: Windows' folder window

bool sorGpuDrawsWindow(); // gs_pcsx2_mirror.cpp: the video card draws the window
namespace
{
    // ---- paths and files (UTF-8 strings, as raylib and the log use)

    fs::path P(const std::string &u8) { return fs::u8path(u8); }
    std::string S(const fs::path &p)
    {
        const auto u = p.u8string();
        return std::string(u.begin(), u.end());
    }
    std::string lower(std::string s)
    {
        for (char &c : s)
            if (c >= 'A' && c <= 'Z')
                c = static_cast<char>(c - 'A' + 'a');
        return s;
    }
    struct ILess
    {
        bool operator()(const std::string &a, const std::string &b) const { return lower(a) < lower(b); }
    };
    using Pairs = std::map<std::string, std::string, ILess>; // C# Dictionary with OrdinalIgnoreCase

    std::string readText(const fs::path &p)
    {
        std::ifstream f(p, std::ios::binary);
        std::string t((std::istreambuf_iterator<char>(f)), {});
        if (t.rfind("\xEF\xBB\xBF", 0) == 0)
            t = t.substr(3);
        return t;
    }
    // File.ReadAllLines: lines split at CR LF, LF or CR
    std::vector<std::string> readLines(const fs::path &p)
    {
        std::vector<std::string> out;
        const std::string t = readText(p);
        std::string cur;
        for (size_t i = 0; i < t.size(); ++i)
        {
            if (t[i] == '\r' || t[i] == '\n')
            {
                out.push_back(cur);
                cur.clear();
                if (t[i] == '\r' && i + 1 < t.size() && t[i + 1] == '\n')
                    ++i;
            }
            else
                cur += t[i];
        }
        if (!cur.empty())
            out.push_back(cur);
        return out;
    }
    void writeText(const fs::path &p, const std::string &t)
    {
        std::ofstream f(p, std::ios::binary | std::ios::trunc);
        f << t;
        if (!f)
            throw std::runtime_error("write " + S(p));
    }
    std::vector<std::string> split(const std::string &s, char c) // C# Split: empty parts kept
    {
        std::vector<std::string> out;
        size_t a = 0;
        for (;;)
        {
            const size_t b = s.find(c, a);
            out.push_back(s.substr(a, b == std::string::npos ? std::string::npos : b - a));
            if (b == std::string::npos)
                return out;
            a = b + 1;
        }
    }
    std::string fileName(const std::string &rel)
    {
        const size_t k = rel.find_last_of("\\/");
        return k == std::string::npos ? rel : rel.substr(k + 1);
    }
    std::string join(const std::string &a, const std::string &b) { return a.empty() ? b : b.empty() ? a : a + "\\" + b; }

    Pairs readPairs(const fs::path &p)
    {
        Pairs d;
        std::error_code ec;
        if (!fs::exists(p, ec))
            return d;
        for (const auto &line : readLines(p))
        {
            const auto x = split(line, '\t');
            if (x.size() == 2 && line.rfind("#", 0) != 0)
                d[x[0]] = x[1];
        }
        return d;
    }
    void writePairs(const fs::path &p, const Pairs &d)
    {
        std::vector<std::pair<std::string, std::string>> v(d.begin(), d.end());
        std::sort(v.begin(), v.end(), [](const auto &x, const auto &y) { return x.first < y.first; }); // Ordinal
        std::string t;
        for (const auto &kv : v)
            t += kv.first + "\t" + kv.second + "\r\n";
        writeText(p, t);
    }

    // ---- the folders: textures\<serial>, its replacements (the MODS FOLDER) and its kit

    std::string serial()
    {
        const std::string s = sorDiscoIni("serial");
        return s == "SLES-52950" || s == "SLUS-20902" ? s : std::string(sorDiscoMio());
    }
    fs::path texDir()
    {
        if (const char *t = std::getenv("SOR_MODS_TEXTURES"); t && *t)
            return P(t) / serial();
        return P(sorCartellaGioco()) / "textures" / serial();
    }
    fs::path modsDir() { return texDir() / "replacements"; }

    // ---- pictures: 32-bit ARGB as C# Bitmap's Format32bppArgb (alpha in the top byte)

    constexpr int K = 4;
    struct Pic
    {
        int W = 0, H = 0;
        std::vector<uint32_t> P;
        Pic() = default;
        Pic(int w, int h) : W(w), H(h), P(static_cast<size_t>(w) * h, 0) {}
    };
    struct Rect
    {
        int X = 0, Y = 0, Width = 0, Height = 0;
        int Right() const { return X + Width; }
        int Bottom() const { return Y + Height; }
        bool Empty() const { return X == 0 && Y == 0 && Width == 0 && Height == 0; }
    };
    struct Piece
    {
        const char *Name;
        Rect R;
        std::vector<Rect> Holes;
    };

    Pic fromImage(Image img)
    {
        ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Pic pic(img.width, img.height);
        const auto *b = static_cast<const unsigned char *>(img.data);
        for (size_t i = 0; i < pic.P.size(); ++i)
            pic.P[i] = (static_cast<uint32_t>(b[i * 4 + 3]) << 24) | (b[i * 4] << 16) | (b[i * 4 + 1] << 8) | b[i * 4 + 2];
        UnloadImage(img);
        return pic;
    }
    Image toImage(const Pic &pic, bool halveAlpha)
    {
        auto *b = static_cast<unsigned char *>(MemAlloc(static_cast<unsigned int>(pic.P.size() * 4)));
        for (size_t i = 0; i < pic.P.size(); ++i)
        {
            const uint32_t c = pic.P[i];
            int a = (c >> 24) & 255;
            if (halveAlpha)
                a = (a + 1) / 2;
            b[i * 4] = (c >> 16) & 255;
            b[i * 4 + 1] = (c >> 8) & 255;
            b[i * 4 + 2] = c & 255;
            b[i * 4 + 3] = static_cast<unsigned char>(a);
        }
        Image img{};
        img.data = b;
        img.width = pic.W;
        img.height = pic.H;
        img.mipmaps = 1;
        img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        return img;
    }
    Pic load(const fs::path &path, bool doubleAlpha)
    {
        std::ifstream f(path, std::ios::binary);
        const std::string d((std::istreambuf_iterator<char>(f)), {});
        if (d.empty())
            throw std::runtime_error("read " + S(path));
        Image img = LoadImageFromMemory(".png", reinterpret_cast<const unsigned char *>(d.data()), static_cast<int>(d.size()));
        if (!img.data)
            throw std::runtime_error("png " + S(path));
        Pic pic = fromImage(img);
        if (doubleAlpha)
            for (auto &c : pic.P)
                c = (static_cast<uint32_t>(std::min(255u, ((c >> 24) & 255) * 2)) << 24) | (c & 0xFFFFFF);
        return pic;
    }
    void save(const Pic &pic, const fs::path &path, bool halveAlpha)
    {
        Image img = toImage(pic, halveAlpha);
        int size = 0;
        unsigned char *png = ExportImageToMemory(img, ".png", &size);
        UnloadImage(img);
        if (!png || size <= 0)
            throw std::runtime_error("png " + S(path));
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        f.write(reinterpret_cast<const char *>(png), size);
        MemFree(png);
        if (!f)
            throw std::runtime_error("write " + S(path));
    }
    Pic crop(const Pic &s, Rect r)
    {
        if (r.X < 0 || r.Y < 0 || r.Right() > s.W || r.Bottom() > s.H)
            throw std::runtime_error("crop outside the picture");
        Pic o(r.Width, r.Height);
        for (int y = 0; y < r.Height; ++y)
            std::copy_n(s.P.begin() + static_cast<size_t>(r.Y + y) * s.W + r.X, r.Width, o.P.begin() + static_cast<size_t>(y) * r.Width);
        return o;
    }
    Pic big(const Pic &s)
    {
        Pic o(s.W * K, s.H * K);
        for (int y = 0; y < o.H; ++y)
            for (int x = 0; x < o.W; ++x)
                o.P[static_cast<size_t>(y) * o.W + x] = s.P[static_cast<size_t>(y / K) * s.W + x / K];
        return o;
    }
    Pic fit(const Pic &s, int w, int h) // a drawing saved at another size: fitted to its place (bicubic, as the launcher)
    {
        if (s.W == w && s.H == h)
            return s;
        Image img = toImage(s, false);
        ImageResize(&img, w, h);
        return fromImage(img);
    }
    uint32_t seen(uint32_t c) { return ((c >> 24) & 255) == 0 ? 0 : c; } // a fully transparent pixel's colour does not count
    bool same(const Pic &a, const Pic &b)
    {
        if (a.W != b.W || a.H != b.H)
            return false;
        for (size_t i = 0; i < a.P.size(); ++i)
            if (seen(a.P[i]) != seen(b.P[i]))
                return false;
        return true;
    }
    bool close(const Pic &a, const Pic &b) // the same picture with slightly different colours (each language's palette)
    {
        if (a.W != b.W || a.H != b.H)
            return false;
        for (size_t i = 0; i < a.P.size(); ++i)
        {
            const uint32_t x = a.P[i], y = b.P[i];
            if (((x >> 24) & 255) == 0 && ((y >> 24) & 255) == 0)
                continue;
            for (int sh = 0; sh < 32; sh += 8)
                if (std::abs(static_cast<int>((x >> sh) & 255) - static_cast<int>((y >> sh) & 255)) > 32)
                    return false;
        }
        return true;
    }
    std::vector<bool> own(const Piece &p)
    {
        std::vector<bool> m(static_cast<size_t>(p.R.Width) * p.R.Height, true);
        for (const Rect &h : p.Holes)
            for (int y = std::max(h.Y, p.R.Y); y < std::min(h.Bottom(), p.R.Bottom()); ++y)
                for (int x = std::max(h.X, p.R.X); x < std::min(h.Right(), p.R.Right()); ++x)
                    m[static_cast<size_t>(y - p.R.Y) * p.R.Width + x - p.R.X] = false;
        return m;
    }
    Pic masked(const Pic &bigPic, const Piece &p) // the parts of another piece left empty
    {
        const auto m = own(p);
        Pic o(bigPic.W, bigPic.H);
        for (int y = 0; y < bigPic.H; ++y)
            for (int x = 0; x < bigPic.W; ++x)
                if (m[static_cast<size_t>(y / K) * p.R.Width + x / K])
                    o.P[static_cast<size_t>(y) * bigPic.W + x] = bigPic.P[static_cast<size_t>(y) * bigPic.W + x];
        return o;
    }
    Rect find(const Pic &small, const Pic &sheet)
    {
        if (small.P.empty())
            return {};
        for (int y = 0; y + small.H <= sheet.H; ++y)
            for (int x = 0; x + small.W <= sheet.W; ++x)
            {
                if (sheet.P[static_cast<size_t>(y) * sheet.W + x] != small.P[0])
                    continue;
                bool ok = true;
                for (int yy = 0; yy < small.H && ok; ++yy)
                    for (int xx = 0; xx < small.W; ++xx)
                        if (sheet.P[static_cast<size_t>(y + yy) * sheet.W + x + xx] != small.P[static_cast<size_t>(yy) * small.W + xx])
                        {
                            ok = false;
                            break;
                        }
                if (ok)
                    return Rect{x, y, small.W, small.H};
            }
        return {};
    }

    // ---- CUSTOM KIT (Launcher.cs class Kit): keep equal

    // the HUD sheet (one per language, same layout) and its pieces, read on the sheet with a grid (game pixels);
    // holes = parts of the place that belong to another piece: left empty in the file and not pasted back
    const char *const kHudSheets[] = {"637e5308", "78e30f6b"};
    const char *const kHudLang[] = {"italian", "english"};
    const std::vector<Piece> kPieces = {
        {"life-bar", {0, 0, 200, 24}, {}},
        {"big-frame", {16, 24, 144, 64}, {{136, 56, 24, 32}, {16, 48, 8, 40}}},
        {"title", {160, 24, 96, 32}, {}},
        {"gauges-with-buttons", {136, 56, 96, 30}, {}},
        {"red-cross", {232, 56, 24, 22}, {}},
        {"see-through-box", {72, 88, 40, 40}, {}},
        {"small-shields", {0, 94, 48, 18}, {}},
        {"red-ticks", {128, 96, 128, 32}, {}},
        {"green-ring", {0, 112, 40, 42}, {}},
        {"numbers", {48, 128, 80, 48}, {}},
        {"parchment", {128, 128, 128, 128}, {}},
        {"playstation-buttons", {0, 156, 48, 50}, {{40, 156, 8, 4}}},
        {"small-frame", {64, 184, 64, 72}, {}},
        {"start-button", {0, 206, 32, 26}, {}},
        {"r2-button", {0, 232, 40, 24}, {}},
    };
    const std::map<std::string, std::string> kNames = {
        {"637e5308", "hud-sheet-italian"}, {"78e30f6b", "hud-sheet-english"}, {"aaed9e3c", "chain-italian"},
        {"f1a305cd", "chain-english"}, {"1075f46b", "parchment-panel"}, {"3ba37f51", "icon-curved-sword"},
        {"3bfac804", "icon-mace"}, {"54d6c580", "start-big"}, {"6020850c", "icon-shield"}, {"6517c2df", "arrow-down"},
        {"7688fc54", "icon-dagger"}, {"90380de7", "icon-halberd"}};
    const char *const kKinds[] = {"hud", "weapons", "characters", "world", "effects", "menus"};
#define SOR_KINDS 6
    const std::regex kRx(R"(^([0-9a-f]+)-([0-9a-f]+)-(?:r(\d+)x(\d+)-)?([0-9a-f]+)\.png$)");
    const char *const kReadme =
        "SHADOW OF ROME RECOMPILED - CUSTOM KIT\r\n\r\n"
        "1. Open a folder: hud\\pieces (life bar, numbers, buttons, frames...), hud\\sheets (whole HUD sheets),\r\n"
        "   weapons, characters, world, effects, menus (or unsorted).\r\n"
        "2. Draw on a picture with any program and save it with the same name, as PNG. Bigger is fine.\r\n"
        "   What is transparent stays transparent in the game.\r\n"
        "3. Choose MODS > CUSTOM KIT again, or just START: your changes go in the pack replacements\\0-kit.\r\n\r\n"
        "To go back to the game's picture, delete the file: CUSTOM KIT makes it again.\r\n"
        "A picture in the wrong folder? Move it into the right one (hud, weapons, characters, world, effects, menus):\r\n"
        "the game remembers it in textures\\<serial>\\my-sorting.tsv.\r\n"
        "In a piece, the empty parts belong to another piece: drawing there changes nothing.\r\n"
        "More pictures: MODS > SAVE TEXTURES ON, play the parts you want, then CUSTOM KIT.\r\n"
        "Words are not here: the game writes most of them letter by letter.\r\n"
        "The pack is a normal PCSX2 texture pack: share the folder 0-kit (rename it), it works in PCSX2 too.\r\n";

    bool isHudSheet(const std::string &n)
    {
        for (const char *h : kHudSheets)
            if (n.compare(0, 8, h) == 0)
                return true;
        return false;
    }
    bool isKind(const std::string &k)
    {
        for (const char *x : kKinds)
            if (k == x)
                return true;
        return false;
    }
    std::string head8(const std::string &n) { return n.substr(0, std::min<size_t>(8, n.size())); }

    std::atomic<int> g_lastMoved{0};

    // Makes the missing kit files, then packs the changed ones. Returns how many pictures are changed (-1: no dumps).
    int kitRun(const fs::path &tex, const fs::path &mods)
    {
        const fs::path dumps = tex / "dumps", kit = tex / "kit";
        std::error_code ec;
        if (!fs::is_directory(dumps, ec))
            return -1;
        std::map<std::string, std::vector<std::string>, ILess> kinds; // file -> kind, what
        const fs::path list = tex / "texture-list.tsv";
        if (fs::exists(list, ec))
            for (const auto &line : readLines(list))
            {
                if (line.rfind("#", 0) == 0 || line.rfind("kind\t", 0) == 0)
                    continue;
                const auto p = split(line, '\t');
                if (p.size() >= 2)
                    kinds[p[1]] = {p[0], p.size() > 5 ? p[5] : ""};
            }
        std::vector<std::string> files;
        for (const auto &e : fs::directory_iterator(dumps))
        {
            if (!e.is_regular_file() || lower(e.path().extension().string()) != ".png")
                continue;
            const std::string n = S(e.path().filename());
            if (!std::regex_match(n, kRx))
                continue;
            if (!kinds.empty() && !isHudSheet(n))
            {
                auto k = kinds.find(n);
                if (k == kinds.end() || !isKind(k->second[0]))
                    continue; // fonts, screen copies
            }
            files.push_back(n);
        }
        std::sort(files.begin(), files.end());
        std::map<std::string, Pic> cache;
        auto dump = [&](const std::string &n) -> const Pic &
        {
            auto it = cache.find(n);
            if (it == cache.end())
                it = cache.emplace(n, load(dumps / P(n), true)).first;
            return it->second;
        };
        std::map<std::string, std::vector<std::string>> sheetsOf; // clut + tail -> whole textures
        for (const auto &n : files)
        {
            std::smatch m;
            std::regex_match(n, m, kRx);
            if (m[3].matched)
                continue;
            sheetsOf[m[2].str() + "-" + m[5].str()].push_back(n);
        }
        // Sorting by moving files: kit\.index.tsv remembers where each picture was put; a picture found in another kind's
        // folder was moved by the player, and its new kind goes in my-sorting.tsv, which wins over texture-list.tsv.
        Pairs index = readPairs(kit / ".index.tsv");
        const fs::path mineFile = tex / "my-sorting.tsv";
        Pairs mySort = readPairs(mineFile);
        int moved = 0;
        if (fs::is_directory(kit, ec))
        {
            std::map<std::string, std::vector<std::string>, ILess> where;
            for (const auto &e : fs::recursive_directory_iterator(kit))
            {
                if (!e.is_regular_file() || lower(e.path().extension().string()) != ".png")
                    continue;
                std::string rel = S(e.path().lexically_relative(kit));
                std::replace(rel.begin(), rel.end(), '/', '\\');
                where[fileName(rel)].push_back(rel);
            }
            std::vector<std::string> keys;
            for (const auto &kv : index)
                keys.push_back(kv.first);
            for (const auto &t : keys)
            {
                const std::string rel = index[t];
                auto l = where.find(fileName(rel));
                if (fs::exists(kit / P(rel), ec) || l == where.end() || l->second.size() != 1)
                    continue;
                index[t] = l->second[0];
                const std::string kindNow = lower(split(l->second[0], '\\')[0]);
                if (l->second[0].find('\\') != std::string::npos && l->second[0].find('\\') > 0)
                {
                    mySort[t] = kindNow;
                    ++moved;
                }
            }
        }
        for (const auto &o : mySort)
        {
            auto k = kinds.find(o.first);
            kinds[o.first] = {o.second, k != kinds.end() ? k->second[1] : ""};
        }
        std::vector<std::pair<std::string, std::string>> whole;                     // kit file, texture
        std::map<std::string, std::vector<std::pair<std::string, Rect>>> cuts;       // sheet -> small textures cut from it
        std::map<std::string, int> count;
        for (const auto &n : files)
        {
            std::smatch m;
            std::regex_match(n, m, kRx);
            const bool region = m[3].matched;
            if (region)
            {
                std::string from;
                Rect at;
                auto l = sheetsOf.find(m[2].str() + "-" + m[5].str());
                if (l != sheetsOf.end())
                    for (const auto &s : l->second)
                    {
                        at = find(load(dumps / P(n), false), load(dumps / P(s), false));
                        if (!at.Empty())
                        {
                            from = s;
                            break;
                        }
                    }
                if (!from.empty())
                {
                    cuts[from].push_back({n, at});
                    continue;
                }
            }
            auto kw = kinds.find(n);
            const std::string kind = kw != kinds.end() ? kw->second[0] : isHudSheet(n) ? "hud" : "unsorted";
            std::string name;
            auto fixed = kNames.find(head8(n));
            if (fixed != kNames.end())
                name = fixed->second;
            else
            {
                const int c = ++count[kind];
                std::string what = kw != kinds.end() ? split(kw->second[1], ';')[0] : "";
                const size_t colon = what.find(':');
                what = lower(what.substr(colon == std::string::npos ? 0 : colon + 1));
                what = std::regex_replace(what, std::regex("[^a-z0-9]+"), "-");
                auto trimDash = [](std::string s)
                {
                    const size_t a = s.find_first_not_of('-');
                    if (a == std::string::npos)
                        return std::string();
                    return s.substr(a, s.find_last_not_of('-') - a + 1);
                };
                what = trimDash(what);
                if (what.size() > 24)
                    what = trimDash(what.substr(0, 24));
                char num[8];
                std::snprintf(num, sizeof num, "%03d", c);
                name = kind + "-" + num + (!what.empty() && (kind == "weapons" || kind == "characters" || kind == "menus") ? "-" + what : "");
            }
            const std::string sub = kind == "hud" ? (region ? "other" : "sheets") : "";
            auto at = index.find(n);
            std::string kitAt;
            if (at != index.end())
                kitAt = at->second;
            else
                index[n] = kitAt = join(join(kind, sub), name + ".png");
            whole.push_back({kitAt, n});
        }
        // the pieces: sheets with the same picture in a piece's place share its file
        std::vector<std::string> hud;
        for (const auto &n : files)
        {
            std::smatch m;
            std::regex_match(n, m, kRx);
            if (isHudSheet(n) && !m[3].matched)
                hud.push_back(n);
        }
        std::vector<std::tuple<std::string, std::vector<std::string>, const Piece *>> pieces;
        for (const Piece &pc : kPieces)
        {
            std::vector<std::vector<std::string>> groups;
            for (const auto &s : hud)
            {
                const Pic mine = masked(big(crop(dump(s), pc.R)), pc);
                bool added = false;
                for (auto &g : groups)
                    if (close(masked(big(crop(dump(g[0]), pc.R)), pc), mine))
                    {
                        g.push_back(s);
                        added = true;
                        break;
                    }
                if (!added)
                    groups.push_back({s});
            }
            for (const auto &g : groups)
            {
                std::string lang;
                if (groups.size() > 1)
                    for (int i = 0; i < 2; ++i)
                        if (head8(g[0]) == kHudSheets[i])
                            lang = std::string("-") + kHudLang[i];
                pieces.emplace_back(std::string("hud\\pieces\\") + pc.Name + lang + ".png", g, &pc);
            }
        }
        // the kit: only the missing files, so the drawings stay; a folder for every kind, to move pictures into
        for (const char *k : kKinds)
            fs::create_directories(kit / k);
        writePairs(kit / ".index.tsv", index);
        if (!mySort.empty())
            writePairs(mineFile, mySort);
        g_lastMoved = moved;
        fs::create_directories(kit);
        if (!fs::exists(kit / "README.txt", ec))
            writeText(kit / "README.txt", kReadme);
        for (const auto &w : whole)
        {
            const fs::path p = kit / P(w.first);
            if (!fs::exists(p, ec))
            {
                fs::create_directories(p.parent_path());
                save(big(dump(w.second)), p, false);
            }
        }
        for (const auto &t : pieces)
        {
            const fs::path p = kit / P(std::get<0>(t));
            if (!fs::exists(p, ec))
            {
                fs::create_directories(p.parent_path());
                const Piece &pc = *std::get<2>(t);
                save(masked(big(crop(dump(std::get<1>(t)[0]), pc.R)), pc), p, false);
            }
        }
        // the pack: what differs from the game
        std::map<std::string, Pic> sheets;
        int changed = 0;
        for (const auto &w : whole)
        {
            const Pic orig = big(dump(w.second));
            Pic mine = fit(load(kit / P(w.first), false), orig.W, orig.H);
            if (!same(mine, orig))
            {
                sheets[w.second] = std::move(mine);
                ++changed;
            }
        }
        for (const auto &t : pieces)
        {
            const Piece &pc = *std::get<2>(t);
            const Pic orig = masked(big(crop(dump(std::get<1>(t)[0]), pc.R)), pc);
            const Pic mine = masked(fit(load(kit / P(std::get<0>(t)), false), orig.W, orig.H), pc);
            if (same(mine, orig))
                continue;
            ++changed;
            const auto ownMask = own(pc);
            for (const auto &s : std::get<1>(t))
            {
                auto it = sheets.find(s);
                if (it == sheets.end())
                    it = sheets.emplace(s, big(dump(s))).first;
                Pic &b = it->second;
                for (int y = 0; y < mine.H; ++y)
                    for (int x = 0; x < mine.W; ++x)
                        if (ownMask[static_cast<size_t>(y / K) * pc.R.Width + x / K])
                            b.P[static_cast<size_t>(pc.R.Y * K + y) * b.W + pc.R.X * K + x] = mine.P[static_cast<size_t>(y) * mine.W + x];
            }
        }
        std::map<std::string, Pic> outp;
        for (const auto &s : sheets)
        {
            outp[s.first] = s.second;
            auto c = cuts.find(s.first);
            if (c != cuts.end())
                for (const auto &cut : c->second)
                {
                    const Rect r = cut.second;
                    Pic part = crop(s.second, Rect{r.X * K, r.Y * K, r.Width * K, r.Height * K});
                    if (!same(part, big(dump(cut.first))))
                        outp[cut.first] = std::move(part);
                }
        }
        const fs::path pack = mods / "0-kit";
        fs::create_directories(pack);
        std::vector<fs::path> old;
        for (const auto &e : fs::directory_iterator(pack))
            if (e.is_regular_file() && lower(e.path().extension().string()) == ".png" && !outp.count(S(e.path().filename())))
                old.push_back(e.path());
        for (const auto &f : old)
            fs::remove(f);
        for (const auto &o : outp)
            save(o.second, pack / P(o.first), true);
        writeText(pack / "README.txt", "Made by MODS > CUSTOM KIT from textures\\" + S(tex.filename()) + "\\kit: " +
                                           std::to_string(changed) + " pictures changed.\r\n");
        return changed;
    }

    // START: packs the kit again only when a kit file is newer than the pack (Kit.BeforePlay)
    bool kitBeforePlay(const fs::path &tex, const fs::path &mods)
    {
        const fs::path kit = tex / "kit", stamp = mods / "0-kit" / "README.txt";
        std::error_code ec;
        if (!fs::is_directory(kit, ec))
            return false;
        const auto built = fs::exists(stamp, ec) ? fs::last_write_time(stamp) : fs::file_time_type::min();
        for (const auto &e : fs::recursive_directory_iterator(kit))
            if (e.is_regular_file() && lower(e.path().extension().string()) == ".png" && fs::last_write_time(e.path()) > built)
            {
                kitRun(tex, mods);
                return true;
            }
        return false;
    }

    // ---- FONTS (Launcher.cs LetterWork, his idea of 15/12/2026: no viewer, a folder). Every letter of the game's
    // fonts as its own picture, four times bigger, one folder per font in textures\<serial>\letters, the PS2's own
    // beside it in original. A letter drawn and saved goes into every picture of the packs that holds it (at FONTS,
    // and at START); a letter deleted comes back as it was before the first change (the copies in
    // replacements\_backup-viewer, the launcher's). letters\.written.tsv: each file as it was last written or used.

    const char *const kMenuPack = "menus-hd", *const kHudPack = "hud-letters-hd", *const kBackupPack = "_backup-viewer";

    struct LBox
    {
        std::string Name;
        int X = 0, Y = 0, W = 0, H = 0;
    };
    struct Glyph
    {
        bool Menu = true;
        std::string Char, Folder, Pack, Id, File;
        int W = 0, H = 0, X = 0, Y = 0;     // the game's size; hud: the cell in the sheet
        std::vector<std::string> Files;     // menu: the pictures that hold it
    };
    struct LetterTables
    {
        std::vector<std::pair<std::string, std::string>> menu; // picture, letter
        std::vector<std::vector<std::string>> glyphs;          // letter, class, x, y, w, h
        std::vector<LBox> boxes;
    };

    const LetterTables &letterTables()
    {
        static const LetterTables t = []
        {
            LetterTables r;
            for (std::string line : split(kLettersTable, '\n'))
            {
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                const auto p = split(line, '\t');
                if (p.size() >= 3 && p[0] == "M")
                    r.menu.push_back({lower(p[1]), p[2]});
                else if (p.size() >= 7 && p[0] == "G")
                    r.glyphs.push_back({p[1], p[2], p[3], p[4], p[5], p[6]});
                else if (p.size() >= 6 && p[0] == "B")
                {
                    LBox b;
                    b.X = std::stoi(p[2]);
                    b.Y = std::stoi(p[3]);
                    b.W = std::stoi(p[4]);
                    b.H = std::stoi(p[5]);
                    b.Name = p[1] + "-845e6ff4b9ea008f-r" + std::to_string(b.W) + "x" + std::to_string(b.H) + "-00002214.png";
                    r.boxes.push_back(b);
                }
            }
            return r;
        }();
        return t;
    }

    std::string hudFolder(const std::string &c) // Launcher.cs Cls
    {
        if (c == "small")
            return "hud-small";
        if (c == "mid1")
            return "hud-medium-1";
        if (c == "mid2")
            return "hud-medium-2";
        if (c == "large")
            return "hud-large";
        if (c == "digits" || c == "ten")
            return "hud-numbers-big";
        if (c == "smalldigits")
            return "hud-numbers-small";
        return "hud-words";
    }

    std::string charName(const std::string &c) // Launcher.cs CharName: Windows file names do not tell a from A
    {
        static const std::map<std::string, std::string> n = {
            {"!", "exclamation"}, {"\"", "quote"}, {"&", "ampersand"}, {"'", "apostrophe"}, {"(", "paren-open"},
            {")", "paren-close"}, {",", "comma"}, {"-", "hyphen"}, {".", "period"}, {"/", "slash"}, {":", "colon"},
            {"?", "question"}, {"+", "plus"}, {"\xC2\xAE", "registered"}};
        if (auto i = n.find(c); i != n.end())
            return i->second;
        if (c.size() == 1 && c[0] >= 'a' && c[0] <= 'z')
            return c + "-lower";
        if (c.size() == 1 && ((c[0] >= 'A' && c[0] <= 'Z') || (c[0] >= '0' && c[0] <= '9')))
            return c;
        std::string o = "u";
        char hex[8];
        for (unsigned char ch : c)
        {
            std::snprintf(hex, sizeof hex, "%02x", ch);
            o += hex;
        }
        return o;
    }

    bool fileThere(const fs::path &p)
    {
        std::error_code ec;
        return fs::exists(p, ec);
    }

    // Every letter this disc's folder holds once (Launcher.cs LetterWork.Build): a menu letter when its picture was
    // saved or is in the HD pack, the HUD font when its sheet's pictures are there.
    std::vector<Glyph> buildGlyphs(const fs::path &tex)
    {
        const LetterTables &t = letterTables();
        const fs::path dumps = tex / "dumps", packs = tex / "replacements";
        std::vector<Glyph> res;
        std::map<std::string, size_t> groups;
        for (const auto &[file, ch] : t.menu)
        {
            if (!fileThere(dumps / P(file)) && !fileThere(packs / kMenuPack / P(file)))
                continue;
            const auto parts = split(file, '-');
            int w = 0, h = 0;
            if (parts.size() >= 3 && parts[2].size() > 1 && parts[2][0] == 'r')
                std::sscanf(parts[2].c_str() + 1, "%dx%d", &w, &h);
            if (w <= 0 || h <= 0)
                continue;
            const std::string size = std::to_string(w) + "x" + std::to_string(h), key = ch + "|" + size;
            auto g = groups.find(key);
            if (g == groups.end())
            {
                Glyph n;
                n.Char = ch;
                n.W = w;
                n.H = h;
                n.Pack = kMenuPack;
                n.Folder = std::string(h <= 20 ? "menu-small-" : "menu-big-") + size;
                g = groups.emplace(key, res.size()).first;
                res.push_back(n);
            }
            res[g->second].Files.push_back(file);
        }
        for (auto &g : res)
        {
            std::sort(g.Files.begin(), g.Files.end());
            g.Id = g.Files.empty() ? "none" : split(g.Files[0], '-')[0];
        }
        std::error_code ec;
        bool hud = fs::is_directory(packs / kHudPack, ec);
        for (const LBox &b : t.boxes)
            hud = hud || fileThere(dumps / P(b.Name));
        if (hud)
            for (const auto &r : t.glyphs)
            {
                Glyph n;
                n.Menu = false;
                n.Char = r[0];
                n.Folder = hudFolder(r[1]);
                n.Pack = kHudPack;
                n.X = std::stoi(r[2]);
                n.Y = std::stoi(r[3]);
                n.W = std::stoi(r[4]);
                n.H = std::stoi(r[5]);
                n.Id = "x" + std::to_string(n.X) + "y" + std::to_string(n.Y);
                res.push_back(n);
            }
        // the file's name: the letter's (A.png, a-lower.png); two of the same in one folder get their id too
        std::map<std::string, int> count;
        for (const auto &g : res)
            ++count[g.Folder + "|" + lower(charName(g.Char))];
        for (auto &g : res)
            g.File = charName(g.Char) + (count[g.Folder + "|" + lower(charName(g.Char))] > 1 ? "__" + g.Id : "") + ".png";
        return res;
    }

    bool covers(const LBox &b, const Glyph &g) { return b.X <= g.X && b.Y <= g.Y && b.X + b.W >= g.X + g.W && b.Y + b.H >= g.Y + g.H; }
    bool touches(const LBox &b, const Glyph &g) { return g.X < b.X + b.W && b.X < g.X + g.W && g.Y < b.Y + b.H && b.Y < g.Y + g.H; }

    // a picture as the eye sees it: the PS2's 0-128 transparency doubled (one drawn with full 0-255 stays as it is)
    Pic forEye(const fs::path &p)
    {
        Pic b = load(p, false);
        uint32_t m = 0;
        for (uint32_t c : b.P)
            m = std::max(m, (c >> 24) & 255);
        if (m <= 128)
            for (auto &c : b.P)
                c = (std::min(255u, ((c >> 24) & 255) * 2) << 24) | (c & 0xFFFFFF);
        return b;
    }

    // the game's own picture of the letter at the game's size (false: not saved yet)
    bool gamePic(const fs::path &tex, const Glyph &g, Pic &out)
    {
        const fs::path dumps = tex / "dumps";
        if (g.Menu)
        {
            for (const auto &f : g.Files)
                if (fileThere(dumps / P(f)))
                {
                    out = forEye(dumps / P(f));
                    return true;
                }
            return false;
        }
        for (const LBox &b : letterTables().boxes)
            if (covers(b, g) && fileThere(dumps / P(b.Name)))
            {
                out = crop(forEye(dumps / P(b.Name)), Rect{g.X - b.X, g.Y - b.Y, g.W, g.H});
                return true;
            }
        return false;
    }

    // the HD letter now in its pack, cut to the letter's cell (false: none yet)
    bool hdPic(const fs::path &tex, const Glyph &g, Pic &out)
    {
        const fs::path dir = tex / "replacements" / g.Pack;
        if (g.Menu)
        {
            for (const auto &f : g.Files)
                if (fileThere(dir / P(f)))
                {
                    out = forEye(dir / P(f));
                    return true;
                }
            return false;
        }
        std::vector<LBox> boxes = letterTables().boxes;
        std::stable_sort(boxes.begin(), boxes.end(), [](const LBox &a, const LBox &b) { return a.W * a.H < b.W * b.H; });
        for (const LBox &b : boxes)
        {
            if (!covers(b, g) || !fileThere(dir / P(b.Name)))
                continue;
            const Pic full = forEye(dir / P(b.Name));
            const int s = full.W / b.W;
            if (s < 1 || full.H != b.H * s)
                continue;
            out = crop(full, Rect{(g.X - b.X) * s, (g.Y - b.Y) * s, g.W * s, g.H * s});
            return true;
        }
        return false;
    }

    void keepOld(const fs::path &tex, const std::string &pack, const std::string &name) // Launcher.cs KeepOldIn
    {
        const fs::path old = tex / "replacements" / P(pack) / P(name), bak = tex / "replacements" / kBackupPack / P(pack) / P(name);
        if (!fileThere(old) || fileThere(bak))
            return;
        fs::create_directories(bak.parent_path());
        fs::copy_file(old, bak);
    }

    // a pixel rectangle copied as it is (no blending)
    void copyRect(const Pic &src, Rect r, Pic &dst, int dx, int dy)
    {
        for (int y = 0; y < r.Height; ++y)
            std::copy_n(src.P.begin() + static_cast<size_t>(r.Y + y) * src.W + r.X, r.Width,
                        dst.P.begin() + static_cast<size_t>(dy + y) * dst.W + dx);
    }

    // The drawn letter into every picture that holds it (Launcher.cs LetterWork.Apply): fitted to 4 times the game's
    // size, the transparency back to the PS2's 0-128. Menu letters: the picture is the letter. HUD letters: its cell
    // goes into every box of the sheet that overlaps it. Each old file is kept once in _backup-viewer. How many.
    bool letterMoved(const Glyph &g);
    int applyLetter(const fs::path &tex, const Glyph &g, const Pic &drawn)
    {
        Pic h = fit(drawn, g.W * K, g.H * K);
        // On parchment the game takes the letter's colour away from the paper and ignores its transparency: a soft edge
        // left pure white was drawn in full (steps, small spikes above e, a, u). So the colour fades with the edge too.
        if (letterMoved(g))
            for (auto &c : h.P)
            {
                const uint32_t a = (c >> 24) & 255;
                c = (c & 0xFF000000u) | ((c >> 16 & 255) * a / 255) << 16 | ((c >> 8 & 255) * a / 255) << 8 | (c & 255) * a / 255;
            }
        for (auto &c : h.P)
            c = (((((c >> 24) & 255) + 1) / 2) << 24) | (c & 0xFFFFFF);
        const fs::path dir = tex / "replacements" / g.Pack;
        fs::create_directories(dir);
        int n = 0;
        if (g.Menu)
            for (const auto &f : g.Files)
            {
                keepOld(tex, g.Pack, f);
                save(h, dir / P(f), false);
                ++n;
            }
        else
            for (const LBox &b : letterTables().boxes)
            {
                const fs::path p = dir / P(b.Name);
                if (!touches(b, g) || !fileThere(p))
                    continue; // a box the pack does not hold: the game's own stays
                Pic box = load(p, false);
                if (box.W != b.W * K || box.H != b.H * K)
                    continue; // not 4 times the game's size: left as it is
                const int x0 = std::max(b.X, g.X), y0 = std::max(b.Y, g.Y), x1 = std::min(b.X + b.W, g.X + g.W),
                          y1 = std::min(b.Y + b.H, g.Y + g.H);
                copyRect(h, Rect{(x0 - g.X) * K, (y0 - g.Y) * K, (x1 - x0) * K, (y1 - y0) * K}, box, (x0 - b.X) * K, (y0 - b.Y) * K);
                keepOld(tex, g.Pack, b.Name);
                save(box, p, false);
                ++n;
            }
        return n;
    }

    // The letter back as the first copy in _backup-viewer holds it (Launcher.cs LetterWork.Undo): menu letters the
    // whole file, HUD letters only their cell. How many pictures changed.
    int undoLetter(const fs::path &tex, const Glyph &g)
    {
        const fs::path dir = tex / "replacements" / g.Pack, bak = tex / "replacements" / kBackupPack / g.Pack;
        int n = 0;
        std::error_code ec;
        if (g.Menu)
        {
            for (const auto &f : g.Files)
                if (fileThere(bak / P(f)) && readText(bak / P(f)) != readText(dir / P(f)))
                {
                    fs::copy_file(bak / P(f), dir / P(f), fs::copy_options::overwrite_existing, ec);
                    n += ec ? 0 : 1;
                }
            return n;
        }
        for (const LBox &b : letterTables().boxes)
        {
            const fs::path old = bak / P(b.Name), live = dir / P(b.Name);
            if (!touches(b, g) || !fileThere(old) || !fileThere(live))
                continue;
            const Pic o = load(old, false);
            Pic l = load(live, false);
            if (o.W != l.W || o.H != l.H || o.W != b.W * K)
                continue;
            const int x0 = std::max(b.X, g.X), y0 = std::max(b.Y, g.Y), x1 = std::min(b.X + b.W, g.X + g.W),
                      y1 = std::min(b.Y + b.H, g.Y + g.H);
            const Rect r{(x0 - b.X) * K, (y0 - b.Y) * K, (x1 - x0) * K, (y1 - y0) * K};
            copyRect(o, r, l, r.X, r.Y);
            save(l, live, false);
            ++n;
        }
        return n;
    }

    std::string fileHash(const fs::path &p) // FNV-1a of the file's bytes
    {
        uint64_t h = 1469598103934665603ull;
        for (unsigned char c : readText(p))
            h = (h ^ c) * 1099511628211ull;
        char s[24];
        std::snprintf(s, sizeof s, "%016llx", static_cast<unsigned long long>(h));
        return s;
    }

    struct LettersDone
    {
        int letters = 0, written = 0, applied = 0, restored = 0, pictures = 0;
    };

    // ---- Letters with their own widths (16/12/2026): the fonts printed by the game's message printer, whose letter
    // numbers are known (classMESSAGE, see sorLetterWidth at the end). Their letters go in the game moved to the left
    // of their box, as the PS2's own (drawn in the middle, they showed crooked), and widths.txt gives the printer
    // each letter's width: its ink plus kLetterGap. The numbers come from the game's own texts (16/12/2026, chat 88:
    // its RAM holds every text as records "character, 0, code, width, 2", so each code was read beside its character):
    // A-Z 28-53, a-z 54-79, the digits 0-9 (0-6 and 8 seen, 7 and 9 in the same row), signs and accents below;
    // " and & were never seen and keep the game's widths, as any letter not here.
    constexpr float kLetterGap = 1.5f; // pixels of the game between two letters
    constexpr int kLetterMargin = 2;   // pixels of the picture left of the ink
    int letterCode(const Glyph &g)
    {
        // read on the American disc from its RAM, on the European one from all its texts (23/12/2026)
        const bool eu = serial() == "SLES-52950";
        if (g.Folder != "menu-small-10x20" || g.Char.empty() || (!eu && serial() != "SLUS-20902"))
            return -1;
        static const std::map<std::string, int> european = {
            {"\x26", 15}, // &
            {"\x3B", 17}, // ;
            {"\x22", 20}, // "
            {"\x7E", 22}, // ~
            {"\x2B", 24}, // +
            {"\xC2\xAE", 26}, // ®
            {"\x5B", 80}, // [
            {"\x5D", 81}, // ]
            {"\xC2\xA1", 82}, // ¡
            {"\xC2\xBF", 83}, // ¿
            {"\xC2\xB0", 85}, // °
            {"\xC3\x80", 86}, // À
            {"\xC3\x81", 87}, // Á
            {"\xC3\x82", 88}, // Â
            {"\xC3\x84", 89}, // Ä
            {"\xC3\x87", 90}, // Ç
            {"\xC3\x88", 91}, // È
            {"\xC3\x89", 92}, // É
            {"\xC3\x8A", 93}, // Ê
            {"\xC3\x8B", 94}, // Ë
            {"\xC3\x8C", 95}, // Ì
            {"\xC3\x8D", 96}, // Í
            {"\xC3\x8E", 97}, // Î
            {"\xC3\x8F", 98}, // Ï
            {"\xC3\x91", 99}, // Ñ
            {"\xC3\x92", 100}, // Ò
            {"\xC3\x93", 101}, // Ó
            {"\xC3\x94", 102}, // Ô
            {"\xC3\x96", 103}, // Ö
            {"\xC3\x9A", 104}, // Ú
            {"\xC3\x9B", 105}, // Û
            {"\xC3\x9C", 106}, // Ü
            {"\xC3\x9F", 107}, // ß
            {"\xC3\xA0", 108}, // à
            {"\xC3\xA1", 109}, // á
            {"\xC3\xA2", 110}, // â
            {"\xC3\xA4", 111}, // ä
            {"\xC3\xA7", 112}, // ç
            {"\xC3\xA8", 113}, // è
            {"\xC3\xA9", 114}, // é
            {"\xC3\xAA", 115}, // ê
            {"\xC3\xAB", 116}, // ë
            {"\xC3\xAC", 117}, // ì
            {"\xC3\xAD", 118}, // í
            {"\xC3\xAE", 119}, // î
            {"\xC3\xAF", 120}, // ï
            {"\xC3\xB1", 121}, // ñ
            {"\xC3\xB2", 122}, // ò
            {"\xC3\xB3", 123}, // ó
            {"\xC3\xB4", 124}, // ô
            {"\xC3\xB6", 125}, // ö
            {"\xC3\xB9", 126}, // ù
            {"\xC3\xBA", 127}, // ú
            {"\xC3\xBB", 128}, // û
            {"\xC3\xBC", 129}, // ü
            {"\xC5\x92", 130}, // Œ
            {"\xC5\x93", 131}, // œ
            {"\xC3\x97", 134}, // ×
            {"\xC3\xB7", 135}, // ÷
            {"\xE2\x80\x9E", 136}, // „
            {"\xC3\x99", 137}, // Ù
            {"\xC2\xBA", 138}, // º
            {"\xC2\xAA", 139}, // ª
        };
        if (eu)
            if (const auto e = european.find(g.Char); e != european.end())
                return e->second;
        static const std::map<std::string, int> signs = {
            {" ", 14}, {"!", 10}, {"?", 11}, {"(", 12}, {")", 13}, {":", 16}, {",", 18}, {".", 19}, {"'", 21},
            {"-", 23}, {"/", 25}, {"\xC2\xAE", 82}, // ® (the texts write it as @; 84 is a second ®, below)
            {"\xC3\xA0", 108}, {"\xC3\xA4", 111}, {"\xC3\xA8", 113}, {"\xC3\xA9", 114}, {"\xC3\xB2", 122},
            {"\xC3\xAC", 117}, // ì: not seen, between è é (113 114) and í (118) in the same order as the others
        };
        if (g.Char.size() == 1)
        {
            const char c = g.Char[0];
            if (c >= 'A' && c <= 'Z')
                return 28 + (c - 'A');
            if (c >= 'a' && c <= 'z')
                return 54 + (c - 'a');
            if (c >= '0' && c <= '9')
                return c - '0';
        }
        const auto it = signs.find(g.Char);
        return it == signs.end() ? -1 : it->second;
    }
    // the same picture for a second code of the game (the ® of the texts that write it as ®, not @)
    int letterCode2(const Glyph &g) { return g.Char == "\xC2\xAE" && letterCode(g) >= 0 ? 84 : -1; }
    bool letterMoved(const Glyph &g) { return g.Folder == "menu-small-10x20"; }
    int inkLeft(const Pic &p, int &right)
    {
        int left = p.W;
        right = 0;
        for (int y = 0; y < p.H; y++)
            for (int x = 0; x < p.W; x++)
                if ((p.P[static_cast<size_t>(y) * p.W + x] >> 24) > 20)
                {
                    left = std::min(left, x);
                    right = std::max(right, x + 1);
                }
        return left;
    }
    Pic movedLeft(const Pic &p)
    {
        int right = 0;
        const int left = inkLeft(p, right), by = left - kLetterMargin;
        if (by <= 0 || left >= p.W)
            return p;
        Pic out(p.W, p.H);
        for (int y = 0; y < p.H; y++)
            for (int x = 0; x + by < p.W; x++)
                out.P[static_cast<size_t>(y) * p.W + x] = p.P[static_cast<size_t>(y) * p.W + x + by];
        return out;
    }
    // spacing.txt in a font's folder (his own fine-tuning): lines "<picture name> <pixels>", e.g. "r-lower -1": that
    // letter's width in the game's pixels made smaller (or bigger), for letters that look apart, as an r before a
    std::map<std::string, float> readSpacing(const fs::path &file)
    {
        std::map<std::string, float> out;
        std::ifstream in(file);
        std::string line;
        while (std::getline(in, line))
        {
            line = line.substr(0, line.find('#'));
            char name[128] = {};
            float px = 0;
            if (std::sscanf(line.c_str(), "%127s %f", name, &px) == 2)
            {
                std::string n = lower(name);
                if (n.size() > 4 && n.compare(n.size() - 4, 4, ".png") == 0)
                    n.resize(n.size() - 4);
                out[n] = std::clamp(px, -8.0f, 8.0f);
            }
        }
        return out;
    }

    // Only for a font he changed: a letter of it put in the game now, or its widths.txt from before (ORIGINAL puts
    // the folder aside with it). Then all its letters get his spacing, also the ones he left as they were.
    void writeWidths(const fs::path &root, const std::vector<Glyph> &glyphs, const std::set<std::string> &changed)
    {
        std::map<std::string, std::string> files; // folder -> text
        std::map<std::string, std::map<std::string, float>> spacing;
        for (const Glyph &g : glyphs)
        {
            const int code = letterCode(g);
            const fs::path file = root / P(g.Folder) / P(g.File);
            if (code < 0 || g.W <= 0 || !fileThere(file) ||
                (!changed.count(g.Folder) && !fileThere(root / P(g.Folder) / "widths.txt")))
                continue;
            if (!spacing.count(g.Folder))
                spacing[g.Folder] = readSpacing(root / P(g.Folder) / "spacing.txt");
            try
            {
                int right = 0;
                const Pic p = movedLeft(load(file, false));
                if (inkLeft(p, right) >= p.W)
                    continue;
                // The printer: pen += 1 + width * 8 * box / 1024 (normal size), so width = (ink + gap - 1) * 128 / box
                std::string stem = lower(g.File);
                stem.resize(stem.size() - 4);
                const auto own = spacing[g.Folder].find(stem);
                const float px = static_cast<float>(right) / K + kLetterGap - 1.0f +
                                 (own != spacing[g.Folder].end() ? own->second : 0.0f);
                const int w = std::clamp(static_cast<int>(std::ceil(px * 128.0f / g.W)), 1, 255);
                files[g.Folder] += std::to_string(code) + " " + std::to_string(w) + "  # " + g.File + "\r\n";
                if (const int code2 = letterCode2(g); code2 >= 0)
                    files[g.Folder] += std::to_string(code2) + " " + std::to_string(w) + "  # " + g.File + "\r\n";
            }
            catch (const std::exception &)
            {
            }
        }
        for (const auto &[folder, text] : files)
            writeText(root / P(folder) / "widths.txt",
                      "# Each letter's width for the game's text printer (code width  # picture), made at START from\r\n"
                      "# the pictures: their ink plus a small gap. Delete this file to have the game's own widths.\r\n" +
                          text);
    }

    // FONTS and START: the letters drawn since last time put into the packs, the deleted ones put back, the missing
    // files written. exportNew = false at START: only what he changed.
    LettersDone lettersRun(const fs::path &tex, bool exportNew)
    {
        LettersDone d;
        const std::vector<Glyph> glyphs = buildGlyphs(tex);
        d.letters = static_cast<int>(glyphs.size());
        const fs::path root = tex / "letters", list = root / ".written.tsv";
        if (glyphs.empty() || (!exportNew && !fileThere(list)))
            return d;
        fs::create_directories(root);
        Pairs state = readPairs(list);
        std::set<std::string> changed; // fonts with a letter put in the game now
        for (const Glyph &g : glyphs)
        {
            // "|edge": put in the game moved to the left (16/12/2026) and with fading edges (24/12/2026); the letters put
            // in before go in once more
            const std::string name = g.Folder + "\\" + g.File;
            const std::string rel = name + (letterMoved(g) ? "|edge" : "");
            const fs::path file = root / P(g.Folder) / P(g.File);
            auto known = state.find(rel);
            if (fileThere(file))
            {
                const std::string h = fileHash(file);
                // A later dump can add another texture for the same letter. Track
                // targets only for applied edits, never for a plain export.
                const std::string targets = rel + "|targets";
                std::string files;
                if (letterMoved(g))
                    for (const auto &f : g.Files)
                        files += f + ";";
                const auto previous = state.find(targets);
                if (known != state.end() && known->second == h && (previous == state.end() || previous->second == files))
                    continue;
                // Old exports also have |left. An untouched dump with no pack
                // must not become a custom font just because the key changed.
                if (letterMoved(g) && known == state.end())
                {
                    const auto old = state.find(name + "|left");
                    const auto original = file.parent_path() / "original" / P(g.File);
                    if (old != state.end() && old->second == h && fileThere(original) && fileHash(original) == h &&
                        std::none_of(g.Files.begin(), g.Files.end(), [&](const auto &f) {
                            return fileThere(tex / "replacements" / g.Pack / P(f));
                        }))
                    {
                        state.erase(old);
                        state[rel] = h;
                        continue;
                    }
                }
                try
                {
                    const int pictures = applyLetter(tex, g, letterMoved(g) ? movedLeft(load(file, false)) : load(file, false));
                    if (!pictures)
                        continue; // no matching HUD sheet yet; retry when the pack is present
                    d.pictures += pictures;
                    state[rel] = h; // only after every write succeeded
                    if (letterMoved(g))
                    {
                        state[targets] = files;
                        state.erase(name + "|left");
                    }
                    ++d.applied;
                    changed.insert(g.Folder);
                    std::printf("[sor] mods: letter %s (%s) put in the game\n", g.File.c_str(), g.Folder.c_str());
                }
                catch (const std::exception &e)
                {
                    std::printf("[sor] mods: letter %s (%s) not used: %s\n", g.File.c_str(), g.Folder.c_str(), e.what());
                }
                continue;
            }
            // ORIGINAL may have moved the folder before the first |edge run.
            const bool legacy = letterMoved(g) && state.erase(name + "|left");
            if (known != state.end() || legacy) // restore once, even with both markers
            {
                d.pictures += undoLetter(tex, g);
                ++d.restored;
                state.erase(rel);
                state.erase(rel + "|targets");
                std::printf("[sor] mods: letter %s (%s) put back as before\n", g.File.c_str(), g.Folder.c_str());
            }
            Pic now, own;
            const bool hasOwn = gamePic(tex, g, own);
            if (!hdPic(tex, g, now))
            {
                if (!hasOwn)
                    continue; // not saved yet: SAVE TEXTURES and play
                now = big(own);
            }
            fs::create_directories(file.parent_path());
            save(now, file, false);
            state[rel] = fileHash(file);
            ++d.written;
            if (hasOwn && !fileThere(root / P(g.Folder) / "original" / P(g.File)))
            {
                fs::create_directories(root / P(g.Folder) / "original");
                save(big(own), root / P(g.Folder) / "original" / P(g.File), false);
            }
        }
        writePairs(list, state);
        writeWidths(root, glyphs, changed);
        if (!fileThere(root / "README.txt"))
            writeText(root / "README.txt",
                      "Shadow of Rome Recompiled - the game's letters\r\n"
                      "\r\n"
                      "One folder per font: menu-small and menu-big (the menus' letters, by size), hud-... (the letters and\r\n"
                      "numbers drawn while you play). Each letter is its own picture, four times the game's size, named after\r\n"
                      "the letter (a-lower.png is the small a). In original: the PS2's own letter at the same size.\r\n"
                      "\r\n"
                      "Draw over a letter (Photopea, GIMP, Paint...), keep its size and its name, save it as PNG, then choose\r\n"
                      "START in the game, or MODS > FONTS again: every picture of the game that holds that letter is rebuilt\r\n"
                      "with yours. TEXTURE MODS must be on.\r\n"
                      "\r\n"
                      "Delete a letter's picture to have the letter back as it was before your first change (then MODS > FONTS\r\n"
                      "or START). Delete a whole folder to have that font back.\r\n"
                      "\r\n"
                      "A letter that is not here yet was never on screen: turn on MODS > SAVE TEXTURES and play the part where it\r\n"
                      "shows, then MODS > FONTS again.\r\n"
                      "\r\n"
                      "Spacing (menu-small): the game puts each letter at the left of its box and leaves after it its ink plus\r\n"
                      "a small gap. A letter that still looks apart (an r before an a) can be moved closer: write in the font's\r\n"
                      "folder a file spacing.txt with a line \"r-lower -1\" (the picture's name and the game's pixels, less or\r\n"
                      "more), then START.\r\n");
        return d;
    }

    std::string fontsAction()
    {
        try
        {
            const fs::path tex = texDir();
            const LettersDone d = lettersRun(tex, true);
            std::printf("[sor] mods: fonts of %s: %d letters, %d written, %d put in the game (%d pictures), %d put back\n",
                        S(tex).c_str(), d.letters, d.written, d.applied, d.pictures, d.restored);
            if (d.letters == 0)
                return "NO LETTERS SAVED YET - SAVE TEXTURES ON, PLAY THE MENUS AND A FIGHT, THEN COME BACK";
            sorApriCartella(S((tex / "letters").lexically_normal().make_preferred()));
            if (d.applied > 0 || d.restored > 0)
                return std::to_string(d.applied + d.restored) + (d.applied + d.restored == 1 ? " LETTER" : " LETTERS") +
                       " CHANGED IN THE GAME - CHOOSE START TO SEE THEM";
            return "FONTS OPEN - DRAW ON A LETTER, SAVE IT, CHOOSE START";
        }
        catch (const std::exception &e)
        {
            std::printf("[sor] mods: fonts failed: %s\n", e.what());
            return "COULD NOT OPEN THE FONTS - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        }
    }

    // ---- MODS FOLDER (Launcher.cs Packs, SortDumps, MakePackFolders): keep equal

    const char *const kPacks[][2] = {
        {"hud", "The bars, numbers and icons drawn over the game while you play."},
        {"menus", "Menus, title screens, loading screens and the texts in them."},
        {"fonts", "The letters and numbers: the small menu font and the big outlined one."},
        {"characters", "Gladiators, soldiers, Romans: skin, faces, clothes, armour."},
        {"weapons", "Swords, axes, spears, shields, bows and their arrows."},
        {"world", "Arenas, streets, walls, floors, buildings, trees, sky."},
        {"effects", "Blood, fire, sparks, smoke, dust, glows."},
    };

    // The saved textures copied by kind into dumps-sorted (copies: PCSX2 saves a texture again when its dump is
    // missing). Returns how many were copied now.
    int sortDumps(const fs::path &tex)
    {
        const fs::path dumps = tex / "dumps";
        std::error_code ec;
        if (!fs::is_directory(dumps, ec))
            return 0;
        Pairs kinds;
        const fs::path list = tex / "texture-list.tsv";
        if (fs::exists(list, ec))
            for (const auto &line : readLines(list))
            {
                if (line.rfind("#", 0) == 0 || line.rfind("kind\t", 0) == 0)
                    continue;
                const auto p = split(line, '\t');
                if (p.size() >= 2 && !p[0].empty() && p[0].find_first_of("\"<>|:*?\\/") == std::string::npos &&
                    std::none_of(p[0].begin(), p[0].end(), [](char c) { return c >= 0 && c < 32; }))
                    kinds[p[1]] = p[0];
            }
        int n = 0;
        for (const auto &e : fs::directory_iterator(dumps))
        {
            if (!e.is_regular_file() || lower(e.path().extension().string()) != ".png")
                continue;
            const std::string name = S(e.path().filename());
            auto k = kinds.find(name);
            const fs::path to = tex / "dumps-sorted" / P(k != kinds.end() ? k->second : "to-sort");
            const fs::path dest = to / P(name);
            if (fs::exists(dest, ec))
                continue;
            fs::create_directories(to);
            fs::copy_file(e.path(), dest);
            ++n;
        }
        // a texture sorted later (a newer list) leaves its old copy in to-sort: drop it
        const fs::path toSort = tex / "dumps-sorted" / "to-sort";
        if (fs::is_directory(toSort, ec))
        {
            std::vector<fs::path> drop;
            for (const auto &e : fs::directory_iterator(toSort))
                if (e.is_regular_file() && lower(e.path().extension().string()) == ".png" && kinds.count(S(e.path().filename())))
                    drop.push_back(e.path());
            for (const auto &f : drop)
                fs::remove(f);
        }
        return n;
    }

    void makePackFolders(const fs::path &mods, const std::string &serialName)
    {
        fs::create_directories(mods);
        writeText(mods / "README.txt",
                  "Shadow of Rome Recompiled - texture mods\r\n"
                  "\r\n"
                  "Put PNG pictures here, named as the game's textures (the names PCSX2 gives them, for example\r\n"
                  "4f07e7f9b8a2d2c1-00003a54.png). Any size works: a bigger picture is used as it is.\r\n"
                  "\r\n"
                  "One folder per pack: hud, menus, fonts, characters, weapons, world, effects, or any folder you make.\r\n"
                  "A folder whose name starts with _ is turned off (rename hud to _hud and its pictures are not used).\r\n"
                  "If the same texture is in two packs, only one of them is used: keep each texture in one pack.\r\n"
                  "\r\n"
                  "To get the game's textures: MODS > SAVE TEXTURES ON, then play. Every texture seen on screen\r\n"
                  "is saved in textures\\" + serialName + "\\dumps. Open this MODS FOLDER again (MODS > MODS FOLDER) and they are\r\n"
                  "copied, sorted by kind, into textures\\" + serialName + "\\dumps-sorted (hud, menus, fonts, characters, weapons,\r\n"
                  "world, effects; to-sort for the ones not known yet). Copy the one you want into the pack of the same kind,\r\n"
                  "draw over it (any size, PNG), keep its name.\r\n"
                  "Turn SAVE TEXTURES off again to play: it slows the game down.\r\n"
                  "\r\n"
                  "movies holds HD films (movie-<number>.mp4: the opening film is movie-0), not textures. A pack can\r\n"
                  "hold films too, in its own movies folder.\r\n");
        std::error_code ec;
        for (const auto &p : kPacks)
        {
            const fs::path on = mods / p[0], off = mods / (std::string("_") + p[0]);
            if (fs::exists(off, ec))
                continue; // the player turned it off: leave it so
            fs::create_directories(on);
            if (!fs::exists(on / "ABOUT.txt", ec))
                writeText(on / "ABOUT.txt", std::string(p[1]) + "\r\n");
        }
    }

    // ---- the actions' messages, and the one thread they run on

    std::mutex g_lock;
    std::string g_message;
    bool g_messageNew = false;
    std::atomic<bool> g_busy{false};

    void say(const std::string &m)
    {
        {
            std::lock_guard<std::mutex> lk(g_lock);
            g_message = m;
            g_messageNew = true;
        }
        std::printf("[sor] mods: %s\n", m.c_str());
        std::fflush(stdout);
    }

    std::string folderAction()
    {
        try
        {
            const fs::path tex = texDir(), mods = tex / "replacements";
            std::error_code ec;
            // the folders per kind and the sorting stay private until they are complete (the author, 11/11/2026): they
            // run only where the private texture-list.tsv is, which the package does not ship
            const bool sorting = fs::exists(tex / "texture-list.tsv", ec);
            int sorted = 0;
            if (sorting)
            {
                makePackFolders(mods, serial());
                sorted = sortDumps(tex);
            }
            else
                fs::create_directories(mods);
            sorApriCartella(S(mods.lexically_normal().make_preferred()));
            return sorted > 0 ? std::to_string(sorted) + " SAVED TEXTURES SORTED BY KIND - IN dumps-sorted"
                   : sorting  ? "ONE FOLDER PER PACK - A NAME STARTING WITH _ TURNS IT OFF"
                              : "PUT PCSX2 TEXTURE PACKS FOR " + serial() + " HERE";
        }
        catch (...)
        {
            return "COULD NOT OPEN THE MODS FOLDER - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        }
    }

    std::string kitAction()
    {
        try
        {
            const fs::path tex = texDir();
            const int n = kitRun(tex, tex / "replacements");
            std::printf("[sor] mods: kit of %s: %d pictures changed, %d moved\n", S(tex).c_str(), n, g_lastMoved.load());
            if (n < 0)
                return "NO SAVED TEXTURES YET - SAVE TEXTURES ON, PLAY, THEN COME BACK";
            sorApriCartella(S((tex / "kit").lexically_normal().make_preferred()));
            return std::string(g_lastMoved > 0 ? "YOUR SORTING IS SAVED - " : "") +
                   (n > 0 ? "KIT OPEN - YOUR CHANGES ARE PACKED - CHOOSE START TO SEE THEM" : "KIT OPEN - DRAW ON A PICTURE, SAVE IT, CHOOSE START");
        }
        catch (const std::exception &e)
        {
            std::printf("[sor] mods: the kit failed: %s\n", e.what());
            return "COULD NOT MAKE THE KIT - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        }
    }

    void runAsync(const char *first, std::function<std::string()> job)
    {
        bool expected = false;
        if (!g_busy.compare_exchange_strong(expected, true))
        {
            say("ONE MOMENT - THE KIT IS STILL BEING MADE");
            return;
        }
        if (first)
            say(first);
        std::thread([job]
                    {
                        const std::string m = job();
                        g_busy = false;
                        say(m);
                    })
            .detach();
    }
    // ---- MODS (his page of 15/12/2026): each kind of picture with EDIT (its kit folder: the CUSTOM KIT), REPLACE (its
    // pack folder, for pictures and packs made by others) and ORIGINAL (both put aside, the game's own back); each
    // font with EDIT and ORIGINAL. Nothing is deleted: what is put aside goes in a _put-aside folder.

    const char *const kKindNames[] = {"HUD", "WEAPONS", "CHARACTERS", "WORLD", "EFFECTS", "MENUS"}; // as kKinds

    std::string stampNow()
    {
        const std::time_t t = std::time(nullptr);
        char b[32] = "";
        if (const std::tm *l = std::localtime(&t))
            std::strftime(b, sizeof b, "%Y-%m-%d %H-%M-%S", l);
        return b;
    }

    fs::path firstPng(const fs::path &dir)
    {
        std::error_code ec;
        if (!fs::is_directory(dir, ec))
            return {};
        std::vector<fs::path> v;
        for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        {
            if (it->is_directory(ec) && S(it->path().filename()).rfind("_", 0) == 0)
            {
                it.disable_recursion_pending();
                continue;
            }
            if (it->is_regular_file(ec) && lower(it->path().extension().string()) == ".png")
                v.push_back(it->path());
        }
        std::sort(v.begin(), v.end());
        return v.empty() ? fs::path{} : v.front();
    }

    bool hasPng(const fs::path &dir) { return !firstPng(dir).empty(); }

    // dir moved into parent\_put-aside\<name> <time>: false when there was nothing to move
    bool putAside(const fs::path &dir, const fs::path &parent)
    {
        std::error_code ec;
        if (!fs::is_directory(dir, ec))
            return false;
        const fs::path to = parent / "_put-aside" / P(S(dir.filename()) + " " + stampNow());
        fs::create_directories(to.parent_path());
        fs::rename(dir, to);
        return true;
    }

    std::string kindEdit(int k)
    {
        try
        {
            const fs::path tex = texDir(), mods = modsDir();
            fs::create_directories(mods);
            const int n = kitRun(tex, mods);
            if (n < 0)
                return "NO PICTURES SAVED YET - TURN ON SAVE TEXTURES, PLAY, THEN EDIT AGAIN";
            sorApriCartella(S((tex / "kit" / kKinds[k]).lexically_normal().make_preferred()));
            return std::string(kKindNames[k]) + " OPEN - DRAW ON A PICTURE, SAVE IT WITH THE SAME NAME, CHOOSE START";
        }
        catch (const std::exception &e)
        {
            std::printf("[sor] mods: edit failed: %s\n", e.what());
            return "COULD NOT MAKE THE PICTURES - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        }
    }

    std::string kindReplace(int k)
    {
        try
        {
            const fs::path tex = texDir(), mods = modsDir();
            sortDumps(tex);
            makePackFolders(mods, serial());
            const fs::path dir = mods / kKinds[k];
            fs::create_directories(dir);
            sorApriCartella(S(dir.lexically_normal().make_preferred()));
            return "PUT " + std::string(kKindNames[k]) + " PICTURES OR A PACK HERE, NAMED AS THE GAME'S - THEN START";
        }
        catch (const std::exception &e)
        {
            std::printf("[sor] mods: replace failed: %s\n", e.what());
            return "COULD NOT OPEN THE FOLDER - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        }
    }

    std::string kindOriginal(int k)
    {
        try
        {
            const fs::path tex = texDir(), mods = modsDir();
            bool any = false;
            if (hasPng(tex / "kit" / kKinds[k]))
                any = putAside(tex / "kit" / kKinds[k], tex / "kit") || any;
            if (hasPng(mods / kKinds[k]))
                any = putAside(mods / kKinds[k], mods) || any;
            std::error_code ec;
            if (fs::is_directory(tex / "kit", ec) && fs::is_directory(tex / "dumps", ec))
                kitRun(tex, mods); // the kit's pack made again without them; the kind's folder back with the game's own
            std::printf("[sor] mods: ORIGINAL %s: %s\n", kKinds[k], any ? "put aside" : "nothing of his");
            return any ? std::string(kKindNames[k]) + ": THE GAME'S OWN PICTURES ARE BACK - YOURS ARE IN _put-aside"
                       : std::string(kKindNames[k]) + ": ALREADY THE GAME'S OWN PICTURES";
        }
        catch (const std::exception &e)
        {
            std::printf("[sor] mods: original failed: %s\n", e.what());
            return "COULD NOT PUT THEM ASIDE - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        }
    }

    std::string fontEdit(const std::string &folder)
    {
        try
        {
            const fs::path tex = texDir();
            const LettersDone d = lettersRun(tex, true);
            if (d.letters == 0)
                return "NO LETTERS SAVED YET - SAVE TEXTURES ON, PLAY THE MENUS AND A FIGHT, THEN COME BACK";
            const fs::path dir = tex / "letters" / P(folder);
            std::error_code ec;
            sorApriCartella(S((fs::is_directory(dir, ec) ? dir : tex / "letters").lexically_normal().make_preferred()));
            return "LETTERS OPEN - DRAW ON A LETTER, SAVE IT WITH THE SAME NAME, CHOOSE START";
        }
        catch (const std::exception &e)
        {
            std::printf("[sor] mods: font edit failed: %s\n", e.what());
            return "COULD NOT OPEN THE LETTERS - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        }
    }

    std::string fontOriginal(const std::string &folder)
    {
        try
        {
            const fs::path tex = texDir(), dir = tex / "letters" / P(folder);
            if (!hasPng(dir))
                return "THESE LETTERS ARE ALREADY THE GAME'S";
            putAside(dir, tex / "letters");
            const LettersDone d = lettersRun(tex, true); // the letters missing now: back as before, files written again
            std::printf("[sor] mods: ORIGINAL font %s: %d letters put back\n", folder.c_str(), d.restored);
            return "THE LETTERS ARE BACK AS BEFORE YOUR CHANGES - YOURS ARE IN letters\\_put-aside";
        }
        catch (const std::exception &e)
        {
            std::printf("[sor] mods: font original failed: %s\n", e.what());
            return "COULD NOT PUT THEM ASIDE - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        }
    }
}

// MODS > MODS FOLDER: the packs' folders made (where the private list is), the saved textures sorted, the folder opened.
void sorModsCartella() { runAsync(nullptr, folderAction); }

// MODS page: the kinds of pictures (HUD, WEAPONS...), a picture of each, and what its buttons do.
int sorModsTipi() { return SOR_KINDS; }
const char *sorModsTipo(int k) { return kKindNames[std::clamp(k, 0, SOR_KINDS - 1)]; }
std::string sorModsAnteprima(int k)
{
    try
    {
        k = std::clamp(k, 0, SOR_KINDS - 1);
        const fs::path tex = texDir();
        // the HUD's first picture by name is a nearly empty piece: the life bar tells what the kind is
        fs::path p = k == 0 ? tex / "kit" / kKinds[k] / "pieces" / "life-bar.png" : fs::path{};
        std::error_code ec;
        if (p.empty() || !fs::is_regular_file(p, ec))
            p = firstPng(tex / "kit" / kKinds[k]);
        if (p.empty())
            p = firstPng(tex / "dumps-sorted" / kKinds[k]);
        return p.empty() ? std::string() : S(p);
    }
    catch (...)
    {
        return "";
    }
}
void sorModsModifica(int k) { runAsync("MAKING THE PICTURES READY - THE FIRST TIME TAKES A WHILE", [k] { return kindEdit(std::clamp(k, 0, SOR_KINDS - 1)); }); }
void sorModsSostituisci(int k) { runAsync(nullptr, [k] { return kindReplace(std::clamp(k, 0, SOR_KINDS - 1)); }); }
void sorModsOriginale(int k) { runAsync("PUTTING YOUR PICTURES ASIDE", [k] { return kindOriginal(std::clamp(k, 0, SOR_KINDS - 1)); }); }

// The fonts this disc's saved textures hold (their folders in letters), in the game's order.
std::vector<std::string> sorModsFontElenco()
{
    std::vector<std::string> out;
    try
    {
        for (const Glyph &g : buildGlyphs(texDir()))
            if (std::find(out.begin(), out.end(), g.Folder) == out.end())
                out.push_back(g.Folder);
    }
    catch (...)
    {
    }
    return out;
}
void sorModsFontModifica(const std::string &f) { runAsync("READING THE LETTERS", [f] { return fontEdit(f); }); }
void sorModsFontOriginale(const std::string &f) { runAsync("PUTTING YOUR LETTERS ASIDE", [f] { return fontOriginal(f); }); }

// MODS > CUSTOM KIT: the kit made or brought up to date, the changed pictures packed, the kit folder opened.
void sorModsKit() { runAsync("MAKING THE KIT - THE FIRST TIME TAKES A WHILE", kitAction); }

// MODS > FONTS: every letter of the game's fonts as its own picture; the drawn ones put in the game, the folder opened.
void sorModsFont() { runAsync("READING THE LETTERS", fontsAction); }

bool sorModsMessaggio(std::string &out)
{
    std::lock_guard<std::mutex> lk(g_lock);
    if (!g_messageNew)
        return false;
    g_messageNew = false;
    out = g_message;
    return true;
}

// At START with TEXTURE MODS on: the drawings saved since the last pack go in it, as the launcher at every PLAY.
void sorModsAllAvvio()
{
    if (std::getenv("SOR_SETTINGS_TEST") && !std::getenv("SOR_MODS_TEXTURES")) // a test of SETTINGS: not the real textures
        return;
    while (g_busy) // the kit still being made from the page: wait for it
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    try
    {
        const fs::path tex = texDir();
        if (kitBeforePlay(tex, tex / "replacements"))
            std::printf("[sor] mods: the kit packed again at START (a drawing was newer)\n");
        const LettersDone d = lettersRun(tex, false); // the letters drawn since FONTS
        if (d.applied > 0 || d.restored > 0)
            std::printf("[sor] mods: at START %d letters put in the game, %d put back\n", d.applied, d.restored);
    }
    catch (const std::exception &e)
    {
        std::printf("[sor] mods: the kit at START failed: %s\n", e.what());
    }
    std::fflush(stdout);
}

// Tests without a window (SOR_MODS_TEST=kit,folder,start): the same work as the rows, the results in the log, then the
// game closes.
void sorModsProva(const char *steps)
{
    for (const auto &step : split(steps, ','))
    {
        if (step == "kit")
            std::printf("[sor] mods test kit: %s\n", kitAction().c_str());
        else if (step.rfind("edit=", 0) == 0)
            std::printf("[sor] mods test edit: %s\n", kindEdit(std::atoi(step.c_str() + 5)).c_str());
        else if (step.rfind("replace=", 0) == 0)
            std::printf("[sor] mods test replace: %s\n", kindReplace(std::atoi(step.c_str() + 8)).c_str());
        else if (step.rfind("original=", 0) == 0)
            std::printf("[sor] mods test original: %s\n", kindOriginal(std::atoi(step.c_str() + 9)).c_str());
        else if (step.rfind("fontoriginal=", 0) == 0)
            std::printf("[sor] mods test font original: %s\n", fontOriginal(step.substr(13)).c_str());
        else if (step == "fontlist")
            for (const auto &f : sorModsFontElenco())
                std::printf("[sor] mods test font: %s\n", f.c_str());
        else if (step == "fonts")
            std::printf("[sor] mods test fonts: %s\n", fontsAction().c_str());
        else if (step == "folder")
            std::printf("[sor] mods test folder: %s\n", folderAction().c_str());
        else if (step == "start")
            sorModsAllAvvio();
        std::fflush(stdout);
    }
    std::_Exit(0);
}

// ---- Letters with their own widths (16/12/2026) ---------------------------------------------------------------------
// The game's message printer (classMESSAGE::print_move_sub) moves the pen after each letter by the width written in the
// message itself (byte 4 of the letter's record: the letters were measured when the texts were made), so a letter drawn
// wider or narrower than the old one lands on its neighbour or leaves a hole. pc/widescreen_gen.py makes the printer ask
// sorLetterWidth first: a font folder of textures/<disc>/letters named "...-<W>x<H>" (the font's letter box, as
// menu-small-10x20) may hold widths.txt, lines "<code> <width>" (the letter's number in the game's font and a width in
// the game's own units; "#" starts a note). A letter not in it, or a font with no file, keeps the game's width.
// SOR_LETTERS_LOG=1 writes logs/letters-widths.txt: each font met, then the first letters printed.
namespace
{
    struct LetterWidths
    {
        int cw = 0, ch = 0;
        std::vector<int16_t> w; // by code, -1 = the game's own
    };
    std::mutex g_lwMutex;
    std::map<uint32_t, LetterWidths> g_lw; // by the font's address in the game
    FILE *g_lwLog = nullptr;
    int g_lwLogLines = 0;

    uint32_t lwRead(const uint8_t *rdram, uint32_t a, int n)
    {
        uint32_t v = 0;
        for (int i = 0; i < n; i++)
            v |= (uint32_t)rdram[(a + (uint32_t)i) & 0x1FFFFFFu] << (8 * i);
        return v;
    }

    // The Russian translation has the European serial and other letters under the same numbers: its own widths stay.
    // With TEXTURE MODS off, or the processor drawing, the letters on screen are the game's: so are their widths (24/12).
    bool lettersOtherText()
    {
        static const bool other = [] {
            const char *lang = std::getenv("SORGS_LANG"), *mods = std::getenv("SORGS_MODS");
            return (lang && *lang) || (mods && *mods == '0') || !sorGpuDrawsWindow();
        }();
        return other;
    }

    LetterWidths lwLoad(const uint8_t *rdram, uint32_t font, int cw, int ch)
    {
        LetterWidths t;
        t.cw = cw;
        t.ch = ch;
        std::error_code ec;
        const std::string tail = "-" + std::to_string(cw) + "x" + std::to_string(ch);
        const fs::path root = texDir() / "letters";
        fs::path file;
        for (fs::directory_iterator it(root, ec), end; !ec && it != end && !lettersOtherText(); it.increment(ec))
        {
            const std::string n = S(it->path().filename());
            if (n.size() > tail.size() && n.compare(n.size() - tail.size(), tail.size(), tail) == 0 &&
                fs::is_regular_file(it->path() / "widths.txt", ec))
            {
                file = it->path() / "widths.txt";
                break;
            }
        }
        int read = 0;
        if (!file.empty())
        {
            std::ifstream in(file);
            std::string line;
            while (std::getline(in, line))
            {
                line = line.substr(0, line.find('#'));
                int code = -1, w = -1;
                if (std::sscanf(line.c_str(), "%d %d", &code, &w) == 2 && code >= 0 && code < 4096 && w >= 0 && w < 256)
                {
                    if ((int)t.w.size() <= code)
                        t.w.resize(code + 1, -1);
                    t.w[code] = (int16_t)w;
                    read++;
                }
            }
        }
        if (g_lwLog)
            std::fprintf(g_lwLog, "font %08x box %dx%d perRow %u perPage %u f18 %u f20 %u widths %s (%d)\n", font, cw, ch,
                         lwRead(rdram, font + 0x14, 4), lwRead(rdram, font + 0x1C, 4), lwRead(rdram, font + 0x18, 4),
                         lwRead(rdram, font + 0x20, 4), file.empty() ? "none" : S(file).c_str(), read);
        return t;
    }
}

uint32_t sorLetterWidth(uint8_t *rdram, uint32_t font, uint32_t rec, uint32_t w, uint32_t site, uint32_t v0, uint32_t v1)
{
    std::lock_guard<std::mutex> lock(g_lwMutex);
    static const bool logOn = [] {
        const char *e = std::getenv("SOR_LETTERS_LOG");
        if (e && *e == '1')
        {
            std::error_code ec;
            fs::create_directories(P(sorCartellaGioco()) / "logs", ec);
            g_lwLog = std::fopen(S(P(sorCartellaGioco()) / "logs" / "letters-widths.txt").c_str(), "w");
        }
        return g_lwLog != nullptr;
    }();
    const int cw = (int16_t)lwRead(rdram, font + 0x10, 2), ch = (int16_t)lwRead(rdram, font + 0x12, 2);
    auto it = g_lw.find(font);
    if (it == g_lw.end() || it->second.cw != cw || it->second.ch != ch)
        it = g_lw.insert_or_assign(font, lwLoad(rdram, font, cw, ch)).first;
    const uint32_t code = lwRead(rdram, rec + 2, 2);
    const std::vector<int16_t> &t = it->second.w;
    const uint32_t out = code < t.size() && t[code] >= 0 ? (uint32_t)t[code] : w;
    // SOR_LETTERS_RAM=<file>: the game's RAM, once, at the 300th letter of the queued printer (its texts are in it)
    if (site == 3)
        if (static int n = 0; ++n == 300)
            if (const char *ram = std::getenv("SOR_LETTERS_RAM"); ram && *ram)
                if (FILE *f = std::fopen(ram, "wb"))
                {
                    std::fwrite(rdram, 1, 0x2000000u, f);
                    std::fclose(f);
                }
    if (logOn && (site == 1 || site == 3))
    {   // every printer/font pair once, wherever it comes in the run (the lines below stop at 4000)
        static std::set<std::pair<uint32_t, uint32_t>> seen;
        static int letters = 0;
        letters++;
        if (seen.insert({site, font}).second)
        {
            std::fprintf(g_lwLog, "first: site %u font %08x box %dx%d at letter #%d\n", site, font, cw, ch, letters);
            std::fflush(g_lwLog);
        }
    }
    if (logOn && (site == 1 || site == 3) && g_lwLogLines < 4000)
    {
        g_lwLogLines++;
        std::fprintf(g_lwLog, "site %u font %08x rec %08x code %u w %u -> %u s6 %d scale %u\n", site, font, rec, code, w, out, (int32_t)v0,
                     v1);
        if (g_lwLogLines % 200 == 0 || g_lwLogLines == 4000)
            std::fflush(g_lwLog);
    }
    return out;
}

// How far a letter of his 10x20 font moves the pen (game pixels), 0 = the game's own font (main_sor.cpp, centering).
float sorLetterStep(int code)
{
    std::lock_guard<std::mutex> lock(g_lwMutex);
    for (const auto &f : g_lw)
        if (f.second.cw == 10 && f.second.ch == 20 && code >= 0 && code < (int)f.second.w.size() && f.second.w[code] >= 0)
            return 1.0f + f.second.w[code] * 80.0f / 1024.0f;
    return 0.0f;
}

// A font of his (16/12/2026): its letters folder (box WxH) has widths.txt, made at START once he changed a letter. The
// message printer's letters of that font then show with the picture's own colour, opaque (main_sor.cpp, primEntry).
bool sorLettersOwn(int boxW, int boxH)
{
    std::lock_guard<std::mutex> lock(g_lwMutex);
    static std::map<std::pair<int, int>, bool> known;
    const auto key = std::make_pair(boxW, boxH);
    if (auto it = known.find(key); it != known.end())
        return it->second;
    bool own = false;
    std::error_code ec;
    const std::string tail = "-" + std::to_string(boxW) + "x" + std::to_string(boxH);
    for (fs::directory_iterator it(texDir() / "letters", ec), end; !ec && it != end && !own && !lettersOtherText(); it.increment(ec))
    {
        const std::string n = S(it->path().filename());
        if (n.size() > tail.size() && n.compare(n.size() - tail.size(), tail.size(), tail) == 0)
        {
            std::ifstream in(it->path() / "widths.txt");
            std::string line;
            int code = -1, w = -1;
            while (!own && std::getline(in, line))
                own = std::sscanf(line.c_str(), "%d %d", &code, &w) == 2;
        }
    }
    known[key] = own;
    std::printf("[sor] letters %dx%d: %s\n", boxW, boxH, own ? "his own font: its own colour, opaque" : "the game's");
    return own;
}

// ---- Exact pen for his 10x20 letters (16/12/2026, rata lettere-remaster-2) ------------------------------------------
// classMESSAGE::print_move_sub (the printer of the ESRB screen and the film's subtitles) moves its pen after each letter by
// tbl + ((width * hs * boxW * scale) >> 10) whole PS2 pixels: the part cut off (up to one pixel per letter) is lost, so
// at 3x or 4x the letters sit on a coarse grid. With the exact pen the fraction is carried from letter to letter (1/1024
// pixel) and the sprite is drawn with it (the GS has 1/16 pixel): pc/widescreen_gen.py patches (American addresses)
// print_move_sub (0x216b84 draw, 0x216bf4 right edge, 0x216c8c advance) and disp_char_sub (0x214e14, 0x214e34).
//   - The right edge the printer measures for centring (this+0x4F94, read by mess_print / get_print_size after a measuring
//     pass) takes the same fraction, so a centred line stays centred.
//   - Only the font box 10x20; only letters drawn by print_move_sub (disp_char_sub checks its caller's return address):
//     the memory card's printer (font_prim_move_sub) stays exactly as it was.
//   - SOR_LETTERS_EXACT=0 turns it all off; by default it is on only when his own letters for menu-small-10x20 are in
//     use (the same check as the widths). SOR_LETTERS_EXACT=1 forces it on (tests).
// SOR_LETTERS_LOG=1 also writes logs/letters-pen.txt: for every letter of that printer its pen (whole pixel + fraction).
namespace
{
    struct PenState
    {
        bool valid = false;
        int32_t x = 0, y = 0; // the pen the next letter should have if nothing moved it
        uint32_t frac = 0;    // its fraction, 1/1024 pixel
    };
    thread_local PenState t_pen;
    thread_local uint32_t t_pen16 = 0;    // set by print_move_sub just before it draws a letter
    thread_local uint32_t t_pen16Cur = 0; // taken by disp_char_sub for the letter being drawn
    FILE *g_penLog = nullptr;
    int g_penLogLines = 0;

    bool penOn()
    {
        static const bool on = [] {
            bool r = false;
            const char *why = "";
            const char *e = std::getenv("SOR_LETTERS_EXACT");
            if (e && *e == '0')
                why = "SOR_LETTERS_EXACT=0";
            else if (e && *e == '1')
            {
                r = true;
                why = "SOR_LETTERS_EXACT=1";
            }
            else if (sorLettersOwn(10, 20))
            {
                r = true;
                why = "his own letters for menu-small-10x20 are in use";
            }
            else
                why = "his letters for menu-small-10x20 not found";
            std::printf("[sor] letters 10x20: exact positions %s (%s)\n", r ? "on" : "off", why);
            std::fflush(stdout);
            if (r)
                if (const char *l = std::getenv("SOR_LETTERS_LOG"); l && *l == '1')
                {
                    std::error_code ec;
                    fs::create_directories(P(sorCartellaGioco()) / "logs", ec);
                    g_penLog = std::fopen(S(P(sorCartellaGioco()) / "logs" / "letters-pen.txt").c_str(), "w");
                }
            return r;
        }();
        return on;
    }

    // The printer's font must be the 10x20 one (box at font+0x10, +0x12), or the chapters' 16x32 with its own widths (26/12).
    bool penFont(const uint8_t *rdram, uint32_t sp)
    {
        const uint32_t font = lwRead(rdram, sp + 0xD0, 4);
        const int w = font ? (int16_t)lwRead(rdram, font + 0x10, 2) : 0, h = font ? (int16_t)lwRead(rdram, font + 0x12, 2) : 0;
        return (w == 10 && h == 20) || (w == 16 && h == 32 && sorLettersOwn(16, 32));
    }

    // The fraction that goes with this pen: kept only if this pen is where the last letter left it.
    uint32_t penSync(int32_t x, int32_t y)
    {
        if (!t_pen.valid || t_pen.x != x || t_pen.y != y)
        {
            t_pen.valid = true;
            t_pen.x = x;
            t_pen.y = y;
            t_pen.frac = 0;
        }
        return t_pen.frac;
    }
}

// Before print_move_sub draws a letter: its sprite gets the pen's fraction (1/16 pixel).
void sorPenDraw(uint8_t *rdram, uint32_t sp, uint32_t penX, uint32_t penY)
{
    t_pen16 = 0;
    if (!penOn() || !penFont(rdram, sp))
        return;
    const uint32_t f = penSync((int16_t)penX, (int16_t)penY);
    t_pen16 = (f + 32) >> 6;
    if (g_penLog && g_penLogLines < 8000)
    {
        std::lock_guard<std::mutex> lock(g_lwMutex);
        std::fprintf(g_penLog, "draw x %d y %d frac1024 %u frac16 %u\n", (int16_t)penX, (int16_t)penY, f, t_pen16);
        if (++g_penLogLines % 100 == 0)
            std::fflush(g_penLog);
    }
}

// The right edge of the letter (for centring): (product + fraction) >> 10 instead of product >> 10.
int32_t sorPenRight(uint8_t *rdram, uint32_t sp, uint32_t penX, uint32_t penY, int32_t prod)
{
    t_pen16 = 0; // the letter is drawn (or measured) by now: nothing pending for another printer
    if (!penOn() || !penFont(rdram, sp))
        return prod >> 10;
    return (int32_t)(prod + (int32_t)penSync((int16_t)penX, (int16_t)penY)) >> 10;
}

// The pen's move: whole pixels returned (as the game's ">> 10"), the rest carried to the next letter.
int32_t sorPenAdvance(uint8_t *rdram, uint32_t sp, uint32_t penX, uint32_t penY, uint32_t tbl, int32_t prod)
{
    if (!penOn() || !penFont(rdram, sp))
    {
        t_pen.valid = false;
        return prod >> 10;
    }
    const int32_t x = (int16_t)penX, y = (int16_t)penY;
    const int32_t total = (int32_t)penSync(x, y) + prod;
    const int32_t whole = total >> 10;
    t_pen.frac = (uint32_t)(total & 1023);
    t_pen.x = (int16_t)(x + (int16_t)((int32_t)(int16_t)tbl + whole));
    t_pen.y = y;
    return whole;
}

// disp_char_sub, left edge: the pending fraction, only for a letter that print_move_sub (return address ra) asks for.
uint32_t sorPenLeft16(uint8_t *rdram, uint32_t sp, uint32_t ra)
{
    t_pen16Cur = 0;
    if (t_pen16 && lwRead(rdram, sp + 0x90, 4) == ra)
        t_pen16Cur = t_pen16;
    t_pen16 = 0;
    return t_pen16Cur;
}
// disp_char_sub, right edge: the same fraction.
uint32_t sorPenRight16() { return t_pen16Cur; }
