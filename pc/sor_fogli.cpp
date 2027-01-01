// The words and digits that share one picture with the game's own art (24/12/2026).
//
// The modern letters ship as pictures of ours (textures\<serial>\replacements\0-modern-letters). Some words of the HUD
// and of LOAD / SAVE sit in one sheet with Capcom's drawings, which must never be in the package: for those the package
// holds only a transparent layer with our letters (textures\<serial>\sheets), and here, before the game starts, the
// sheet is read from the player's own disc, the old words are taken out, the layer goes on top and the result is saved
// in textures\<serial>\replacements\0-from-your-disc, where sor-gs.dll finds it as any other replacement.
//
// sheets.txt, one block per picture:
//   S <file name> <offset in IMAGE0.IMG> <picture of the block> <FNV-1a 64 of pixels + palette> <x> <y> <w> <h>
//   M same fields as S, the art of the menus (29/12/2026, the author chose «originale ripulita»): no layer of ours, the disc's
//     picture 4 times bigger, its own grain put back, a little more contrast. Always with an A line. Region of 513: the last again
//   R <x> <y> <w> <h>   this box becomes empty (letters with their own edge)
//   C <x> <y> <w> <h>   the dark ink of this box is painted over with the paper around it
//   A <w> <h>           made sharp by the network of sor_upscale.cpp, from the whole w x h picture (26/12/2026): the metal
//                       of the HUD, too fine to be redrawn by hand. Without resources/upscale-x4.bin: smoothed as before
//   P <file name>       a whole picture of ours, the same on both discs: copied from textures\new-skies (one copy in the
//                       download instead of two). No such file there: taken out again, the game's own is back.
// Boxes in the sheet's own pixels, from the corner of the part taken; the layers are 4 times as big.
// Made once; everything again when the disc, sheets.txt, a layer, a sky or the packs that win change. A picture of a texture pack with the same name wins: ours is removed.
// A block that is not the expected one (a translated disc) is left alone. Alpha is the PS2's: 128 = full.
#include "raylib.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>
#include <string>
#include <vector>

std::string sorCartellaGioco(); // sor_disco.cpp: the game's folder, UTF-8
bool sorUpscaleLoad(const std::string &file); // sor_upscale.cpp
bool sorUpscale(const std::vector<float> &rgb, int w, int h, std::vector<float> &out);
#if defined(SOR_REGION_USA) // this program's disc: never from the name of the exe, which a player may change
static const char *const kSerial = "SLUS-20902";
#else
static const char *const kSerial = "SLES-52950";
#endif

namespace
{
    namespace fs = std::filesystem;
    const int kScale = 4;
    bool g_lightPaper = false; // a texture pack brings its own HUD sheet, whose paper (the talks' windows) is light

    struct Box
    {
        char op;
        int x, y, w, h;
    };
    struct Sheet
    {
        std::string name;
        uint64_t offset = 0, hash = 0;
        unsigned picture = 0;
        int x = 0, y = 0, w = 0, h = 0;
        std::vector<Box> boxes;
        bool menu = false;
        bool whole = false; // P
        int aw = 0, ah = 0; // A
    };
    struct Pixels
    {
        int w = 0, h = 0;
        std::vector<Color> p;
    };

    // size and date of a file, "-" when it is not there
    std::string stamp(const fs::path &p)
    {
        std::error_code a, b;
        const auto bytes = fs::file_size(p, a);
        const auto date = fs::last_write_time(p, b).time_since_epoch().count();
        return a || b ? "-" : std::to_string(static_cast<unsigned long long>(bytes)) + " " + std::to_string(static_cast<long long>(date));
    }

    uint32_t le32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24); }

    std::string readText(const fs::path &p)
    {
        std::ifstream f(p, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }

    std::vector<Sheet> parse(const std::string &text)
    {
        std::vector<Sheet> out;
        std::istringstream all(text);
        for (std::string line; std::getline(all, line);)
        {
            std::istringstream l(line);
            std::string op;
            l >> op;
            if (op == "S" || op == "M")
            {
                Sheet s;
                s.menu = op == "M";
                std::string hash;
                l >> s.name >> s.offset >> s.picture >> hash >> s.x >> s.y >> s.w >> s.h;
                s.hash = std::strtoull(hash.c_str(), nullptr, 16);
                if (!l || s.w <= 0 || s.h <= 0 || s.name.find_first_of("/\\:") != std::string::npos)
                    return {};
                out.push_back(s);
            }
            else if (op == "P")
            {
                Sheet s;
                s.whole = true;
                l >> s.name;
                if (!l || s.name.find_first_of("/\\:") != std::string::npos)
                    return {};
                out.push_back(s);
            }
            else if (!out.empty() && !out.back().whole && op == "A")
            {
                Sheet &s = out.back();
                l >> s.aw >> s.ah;
                if (!l || s.aw > 512 || s.ah > 512 || s.x < 0 || s.y < 0 || s.x + s.w > s.aw + int(s.menu) || s.y + s.h > s.ah + int(s.menu))
                    return {};
            }
            else if (!out.empty() && !out.back().whole && (op == "R" || op == "C"))
            {
                Box b{op[0], 0, 0, 0, 0};
                l >> b.x >> b.y >> b.w >> b.h;
                const Sheet &s = out.back();
                if (!l || b.x < 0 || b.y < 0 || b.w <= 0 || b.h <= 0 || int64_t(b.x) + b.w > s.w || int64_t(b.y) + b.h > s.h)
                    return {};
                out.back().boxes.push_back(b);
            }
        }
        return out;
    }

    // Where IMAGE0.IMG starts: the installed disc's own file, or its place inside the disc image (ISO 9660, root folder).
    bool openArchive(const std::string &disc, std::ifstream &f, uint64_t &start)
    {
        const fs::path p = fs::u8path(disc);
        start = 0;
        if (p.extension() == ".index")
        {
            f.open(p.parent_path() / "IMAGE0.IMG", std::ios::binary);
            return bool(f);
        }
        f.open(p, std::ios::binary);
        uint8_t v[2048];
        if (!f.seekg(16 * 2048) || !f.read(reinterpret_cast<char *>(v), 2048) || std::memcmp(v + 1, "CD001", 5))
            return false;
        const uint32_t lba = le32(v + 156 + 2), bytes = std::min<uint32_t>(le32(v + 156 + 10), 1u << 20);
        std::vector<uint8_t> d(bytes);
        if (!f.seekg(uint64_t(lba) * 2048) || !f.read(reinterpret_cast<char *>(d.data()), bytes))
            return false;
        for (uint32_t i = 0; i + 33 < bytes;)
        {
            const uint32_t len = d[i];
            if (!len)
            {
                i = (i / 2048 + 1) * 2048; // records do not cross a sector
                continue;
            }
            if (i + len > bytes)
                return false;
            const uint32_t n = d[i + 32];
            if (n >= 10 && 33 + n <= len && !std::memcmp(d.data() + i + 33, "IMAGE0.IMG", 10))
            {
                start = uint64_t(le32(d.data() + i + 2)) * 2048;
                return true;
            }
            i += len;
        }
        return false;
    }

    // The archives' LZSS (the game's own at 0x29FCC0).
    bool unpack(const std::vector<uint8_t> &in, std::vector<uint8_t> &out, size_t expected)
    {
        uint8_t ring[4096] = {};
        size_t at = 4078, i = 0;
        out.clear();
        out.reserve(expected);
        auto put = [&](uint8_t v) { out.push_back(v); ring[at] = v; at = (at + 1) & 4095; };
        while (i < in.size() && out.size() < expected)
        {
            const uint8_t flags = in[i++];
            for (int bit = 0; bit < 8 && i < in.size() && out.size() < expected; ++bit)
            {
                if (flags & (1 << bit))
                {
                    put(in[i++]);
                    continue;
                }
                if (i + 2 > in.size())
                    return false;
                const unsigned lo = in[i], hi = in[i + 1], ref = lo + ((hi & 240) << 4);
                i += 2;
                for (unsigned j = 0; j < (hi & 15) + 3; ++j)
                    put(ring[(ref + j) & 4095]);
            }
        }
        return out.size() == expected;
    }

    // One picture of an OIM3 block (8 bit, pixels in plain order), only when it is exactly the expected one.
    bool picture(std::ifstream &f, uint64_t start, const Sheet &s, Pixels &out)
    {
        uint8_t head[16];
        f.clear();
        if (!f.seekg(start + s.offset) || !f.read(reinterpret_cast<char *>(head), 16) || std::memcmp(head, "CPK0", 4))
            return false;
        const uint32_t packed = le32(head + 4), size = le32(head + 8);
        if (packed <= 16 || packed > (8u << 20) || size < 48 || size > (8u << 20))
            return false;
        std::vector<uint8_t> in(packed - 16), b;
        if (!f.read(reinterpret_cast<char *>(in.data()), in.size()) || !unpack(in, b, size) || std::memcmp(b.data(), "OIM3", 4))
            return false;
        const unsigned n = b[11], palettes = b[12];
        if (b[13] || s.picture >= n || (1u + n + palettes) * 16 > size)
            return false;
        const uint8_t *e = b.data() + 16 + s.picture * 16;
        const uint32_t off = le32(e);
        const unsigned w = 1u << (e[8] & 15), h = 1u << (e[9] & 15), pal = le32(e + 12);
        const bool four = s.menu && e[10] == 20;
        if ((!four && e[10] != 19) || pal >= palettes)
            return false;
        const uint32_t po = le32(b.data() + 16 + (n + pal) * 16);
        const unsigned bytes = four ? (w * h + 1) / 2 : w * h, colors = four ? 16 : 256;
        if (uint64_t(off) + bytes > size || uint64_t(po) + 4 * colors > size || s.x < 0 || s.y < 0 ||
            int64_t(s.x) + s.w > int64_t(w) + int(s.menu) || int64_t(s.y) + s.h > int64_t(h) + 1 ||
            (s.menu && (s.w > 513 || s.h > 513)))
            return false;
        uint8_t table[1024];
        for (unsigned i = 0; i < colors; ++i)
        {
            const unsigned j = four ? i : ((i & 231) | ((i & 8) << 1) | ((i & 16) >> 1));
            std::memcpy(table + i * 4, b.data() + po + j * 4, 4);
        }
        uint64_t id = 14695981039346656037ULL;
        for (unsigned i = 0; i < bytes; ++i)
            id = (id ^ b[off + i]) * 1099511628211ULL;
        for (unsigned i = 0; i < colors * 4; ++i)
            id = (id ^ table[i]) * 1099511628211ULL;
        if (id != s.hash)
            return false;
        out.w = s.w;
        out.h = s.h;
        out.p.resize(size_t(s.w) * s.h);
        for (int y = 0; y < s.h; ++y)
            for (int x = 0; x < s.w; ++x)
            {
                // A 513th sample belongs to the edge, never read beyond the disc image.
                unsigned at = std::min<unsigned>(s.y + y, h - 1) * w + std::min<unsigned>(s.x + x, w - 1);
                unsigned index = four ? (b[off + at / 2] >> ((at & 1) * 4)) & 15 : b[off + at];
                std::memcpy(&out.p[size_t(y) * s.w + x], table + 4 * index, 4);
            }
        return true;
    }

    // The dark ink of a box, and one pixel around it, painted with the paper near it.
    void clean(Pixels &im, const Box &b)
    {
        auto at = [&](int x, int y) -> Color & { return im.p[size_t(y) * im.w + x]; };
        auto light = [&](int x, int y) { const Color &c = at(x, y); return (c.r + c.g + c.b) / 3; };
        std::vector<int> all;
        for (int y = b.y; y < b.y + b.h; ++y)
            for (int x = b.x; x < b.x + b.w; ++x)
                if (at(x, y).a > 60)
                    all.push_back(light(x, y));
        if (all.empty())
            return;
        std::nth_element(all.begin(), all.begin() + all.size() * 7 / 10, all.end());
        const int paper = all[all.size() * 7 / 10], limit = paper * 82 / 100;
        std::vector<uint8_t> ink(size_t(b.w) * b.h, 0), grown;
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x)
                ink[size_t(y) * b.w + x] = at(b.x + x, b.y + y).a > 60 && light(b.x + x, b.y + y) < limit;
        grown = ink;
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x)
                for (int k = 0; k < 9 && !grown[size_t(y) * b.w + x]; ++k)
                {
                    const int xx = x + k % 3 - 1, yy = y + k / 3 - 1;
                    if (xx >= 0 && yy >= 0 && xx < b.w && yy < b.h && ink[size_t(yy) * b.w + xx])
                        grown[size_t(y) * b.w + x] = 1;
                }
        const Pixels old = im;
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x)
            {
                if (!grown[size_t(y) * b.w + x])
                    continue;
                double r = 0, g = 0, bl = 0, sum = 0;
                for (int radius = 8; radius <= 32 && sum <= 0; radius *= 2)
                    for (int yy = std::max(0, y - radius); yy <= std::min(b.h - 1, y + radius); ++yy)
                        for (int xx = std::max(0, x - radius); xx <= std::min(b.w - 1, x + radius); ++xx)
                        {
                            const Color &c = old.p[size_t(b.y + yy) * im.w + b.x + xx];
                            if (grown[size_t(yy) * b.w + xx] || c.a <= 60)
                                continue;
                            const double d = (xx - x) * (xx - x) + (yy - y) * (yy - y), w = 1 / (1 + d * d / 16);
                            r += w * c.r, g += w * c.g, bl += w * c.b, sum += w;
                        }
                if (sum <= 0)
                    continue;
                Color &c = at(b.x + x, b.y + y);
                const int grain = int((uint32_t(x * 73856093) ^ uint32_t(y * 19349663)) % 7) - 3; // the paper is never flat
                auto v = [&](double z) { return static_cast<unsigned char>(std::clamp(int(z / sum + .5) + grain, 0, 255)); };
                c.r = v(r), c.g = v(g), c.b = v(bl);
            }
    }

    // The whole picture of a sheet 4 times bigger, colour and transparency apart; the last one is kept for its cuts.
    const std::vector<Color> *sharp(std::ifstream &f, uint64_t start, const Sheet &s)
    {
        static std::vector<Color> last;
        static uint64_t lastHash = 0;
        if (!s.aw || !sorUpscaleLoad(sorCartellaGioco() + "/resources/upscale-x4.bin"))
            return nullptr;
        if (lastHash == s.hash + s.picture && !last.empty())
            return &last;
        Sheet all = s;
        all.x = all.y = 0;
        all.w = s.aw;
        all.h = s.ah;
        Pixels im;
        if (!picture(f, start, all, im))
            return nullptr;
        // The languages' sheets hold the same metal and differ in their words, which are taken out: made once, used again.
        static Pixels first;
        static std::vector<Color> firstBig;
        if (s.w == s.aw && s.h == s.ah && first.w == im.w && first.h == im.h)
        {
            int other = 0; // points that are not the same: one to three stray ones between two languages
            for (int y = 0; other <= 8 && y < im.h; ++y)
                for (int x = 0; x < im.w; ++x)
                {
                    const Color p = im.p[size_t(y) * im.w + x], q = first.p[size_t(y) * im.w + x];
                    if ((p.a < 8 && q.a < 8) || (std::abs(p.r - q.r) <= 24 && std::abs(p.g - q.g) <= 24 && std::abs(p.b - q.b) <= 24 && std::abs(p.a - q.a) <= 24))
                        continue;
                    bool out = false;
                    for (const Box &e : s.boxes)
                        out = out || (e.op == 'R' && x >= e.x && x < e.x + e.w && y >= e.y && y < e.y + e.h);
                    other += !out;
                }
            if (other <= 8)
            {
                last = firstBig;
                lastHash = s.hash + s.picture;
                return &last;
            }
        }
        const int w = im.w, h = im.h;
        std::vector<float> rgb(size_t(w) * h * 3), al(rgb.size()), big, bigA;
        std::vector<uint8_t> known(size_t(w) * h), grown;
        for (size_t i = 0; i < known.size(); ++i)
        {
            const Color c = im.p[i];
            known[i] = c.a > 6;
            rgb[i * 3] = c.r / 255.f, rgb[i * 3 + 1] = c.g / 255.f, rgb[i * 3 + 2] = c.b / 255.f;
            al[i * 3] = al[i * 3 + 1] = al[i * 3 + 2] = std::min(1.f, c.a / 128.f);
        }
        for (int turn = 0; turn < 24; ++turn) // the clear parts take the colour beside them: no dark line at the edges
        {
            grown = known;
            const std::vector<float> old = rgb;
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                {
                    const size_t i = size_t(y) * w + x;
                    if (known[i])
                        continue;
                    float c[3] = {}, n = 0;
                    for (int yy = std::max(0, y - 1); yy <= std::min(h - 1, y + 1); ++yy)
                        for (int xx = std::max(0, x - 1); xx <= std::min(w - 1, x + 1); ++xx)
                            if (const size_t j = size_t(yy) * w + xx; known[j])
                                c[0] += old[j * 3], c[1] += old[j * 3 + 1], c[2] += old[j * 3 + 2], n += 1;
                    if (n > 0)
                        rgb[i * 3] = c[0] / n, rgb[i * 3 + 1] = c[1] / n, rgb[i * 3 + 2] = c[2] / n, grown[i] = 1;
                }
            known.swap(grown);
        }
        if (!sorUpscale(rgb, w, h, big))
            return nullptr;
        if (s.menu) // smooth edge of the paper: no second turn of the network for it
        {
            bigA.resize(big.size());
            for (int y = 0; y < h * kScale; ++y)
                for (int x = 0; x < w * kScale; ++x)
                {
                    const float fx = std::clamp((x + .5f) / kScale - .5f, 0.f, float(w - 1)), fy = std::clamp((y + .5f) / kScale - .5f, 0.f, float(h - 1));
                    const int x0 = int(fx), y0 = int(fy), x1 = std::min(x0 + 1, w - 1), y1 = std::min(y0 + 1, h - 1);
                    const float u = fx - x0, v = fy - y0;
                    auto at = [&](int xx, int yy) { return al[(size_t(yy) * w + xx) * 3]; };
                    bigA[(size_t(y) * w * kScale + x) * 3 + 1] = (at(x0, y0) * (1 - u) + at(x1, y0) * u) * (1 - v) + (at(x0, y1) * (1 - u) + at(x1, y1) * u) * v;
                }
        }
        else if (!sorUpscale(al, w, h, bigA))
            return nullptr;
        last.resize(size_t(w) * h * 16);
        auto byte = [](float z, float k) { return static_cast<unsigned char>(std::clamp(int(z * k + .5f), 0, 255)); };
        for (size_t i = 0; i < last.size(); ++i)
        {
            const float a = bigA[i * 3 + 1] < .02f ? 0.f : bigA[i * 3 + 1];
            last[i] = Color{byte(big[i * 3], 255), byte(big[i * 3 + 1], 255), byte(big[i * 3 + 2], 255), byte(a, 128)};
        }
        lastHash = s.hash + s.picture;
        if (s.w == s.aw && s.h == s.ah && s.aw == 256 && s.ah == 256)
            first = im, firstBig = last;
        return &last;
    }

    // The first start takes some seconds: a line on the window, or it looks stuck.
    void waitPage(size_t done, size_t all)
    {
        static double shown = -1;
        if (!IsWindowReady() || (shown >= 0 && GetTime() - shown < .1))
            return;
        shown = GetTime();
        static const Font font = [] {
            const std::string file = sorCartellaGioco() + "/resources/fonts/Cinzel-SemiBold.ttf";
            Font f = FileExists(file.c_str()) ? LoadFontEx(file.c_str(), 64, nullptr, 0) : GetFontDefault();
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            return f;
        }();
        const float W = float(GetScreenWidth()), H = float(GetScreenHeight()), size = H / 24;
        auto line = [&](const char *t, float y, float z, Color c) {
            const Vector2 m = MeasureTextEx(font, t, z, z / 16);
            DrawTextEx(font, t, {(W - m.x) / 2, y}, z, z / 16, c);
        };
        BeginDrawing();
        ClearBackground(BLACK);
        line("PREPARING THE PICTURES", H * .43f, size, Color{244, 234, 219, 255});
        line("Only the first time", H * .43f + size * 1.5f, size * .55f, Color{156, 143, 127, 255});
        const float bar = W * .24f;
        DrawRectangleRec({(W - bar) / 2, H * .43f + size * 2.8f, bar, 3}, Color{70, 60, 50, 255});
        DrawRectangleRec({(W - bar) / 2, H * .43f + size * 2.8f, bar * done / std::max<size_t>(1, all), 3}, Color{217, 178, 95, 255});
        if (const char *photo = std::getenv("SOR_WAIT_PHOTO"); photo && done * 2 > all) // tests
        {
            rlDrawRenderBatchActive();
            Image i = LoadImageFromScreen();
            ExportImage(i, photo);
            UnloadImage(i);
        }
        EndDrawing();
    }

    bool g_retry = false; // a picture could not be written (a full disk): everything again at the next start

    bool saveSheet(std::vector<Color> &out, int W, int H, const fs::path &outFile)
    {
        Image done{out.data(), W, H, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        int size = 0;
        unsigned char *png = ExportImageToMemory(done, ".png", &size);
        if (!png || size <= 0)
        {
            g_retry = true;
            return false;
        }
        const fs::path half = fs::path(outFile).concat(".part"); // never a half-written picture under its real name
        bool ok;
        {
            std::ofstream o(half, std::ios::binary | std::ios::trunc);
            ok = bool(o.write(reinterpret_cast<const char *>(png), size));
            o.close(); // the last bytes are written here: a full disk shows now
            ok = ok && !o.fail();
        }
        MemFree(png);
        std::error_code ec;
        if (ok)
            fs::rename(half, outFile, ec);
        if (!ok || ec)
        {
            std::error_code gone;
            fs::remove(half, gone);
            g_retry = true;
            return false;
        }
        return true;
    }

    // smooth noise -1..1, the same at every start: bumps of px x py points
    float bumps(int x, int y, float px, float py, uint32_t seed)
    {
        auto at = [seed](uint32_t a, uint32_t b) {
            uint32_t n = (a * 73856093u) ^ (b * 19349663u) ^ seed;
            n = (n ^ (n >> 13)) * 1274126177u;
            return float((n ^ (n >> 16)) & 65535u) / 32767.5f - 1.f;
        };
        const float u = x / px, v = y / py;
        const uint32_t i = uint32_t(u), j = uint32_t(v);
        float fu = u - i, fv = v - j;
        fu = fu * fu * (3 - 2 * fu), fv = fv * fv * (3 - 2 * fv);
        return (at(i, j) * (1 - fu) + at(i + 1, j) * fu) * (1 - fv) + (at(i, j + 1) * (1 - fu) + at(i + 1, j + 1) * fu) * fv;
    }

    // M. The network draws clean edges but irons the paper flat: part of what the small picture had and the big one lost comes
    // back, the edges a little sharper, then a fine grain and contrast around the mean of the whole sheet (so the pieces cut
    // from one sheet still match). The recipe tried in dopo-296/menu-sfondi/ricetta.py.
    bool menuPicture(std::ifstream &f, uint64_t start, const Sheet &s, const fs::path &outFile)
    {
        const std::vector<Color> *big = sharp(f, start, s);
        Sheet all = s;
        all.x = all.y = 0, all.w = s.aw, all.h = s.ah;
        Pixels im;
        if (!big || !picture(f, start, all, im))
            return false; // no network: the game's own picture stays
        const int BW = im.w * kScale;
        std::vector<float> low(size_t(im.w) * im.h * 3), lost(low.size()); // the big picture made small again; what it lost
        double mean[3] = {}, sum = 0;
        for (int y = 0; y < im.h; ++y)
            for (int x = 0; x < im.w; ++x)
            {
                const size_t i = (size_t(y) * im.w + x) * 3;
                const Color o = im.p[size_t(y) * im.w + x];
                float c[3] = {};
                for (int k = 0; k < 16; ++k)
                {
                    const Color &q = (*big)[size_t(y * kScale + k / 4) * BW + x * kScale + k % 4];
                    c[0] += q.r / 16.f, c[1] += q.g / 16.f, c[2] += q.b / 16.f;
                }
                const float own[3] = {float(o.r), float(o.g), float(o.b)};
                for (int k = 0; k < 3; ++k)
                {
                    low[i + k] = c[k];
                    lost[i + k] = o.a > 100 ? own[k] - c[k] : 0.f;
                    mean[k] += own[k] * o.a;
                }
                sum += o.a;
            }
        for (double &m : mean)
            m /= std::max(1., sum);
        const int W = s.w * kScale, H = s.h * kScale;
        std::vector<Color> out(size_t(W) * H);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                const int bx = std::min(s.x * kScale + x, BW - 1), by = std::min(s.y * kScale + y, im.h * kScale - 1);
                const Color q = (*big)[size_t(by) * BW + bx];
                if (!q.a)
                {
                    out[size_t(y) * W + x] = Color{0, 0, 0, 0};
                    continue;
                }
                const float fx = std::clamp((bx + .5f) / kScale - .5f, 0.f, float(im.w - 1)), fy = std::clamp((by + .5f) / kScale - .5f, 0.f, float(im.h - 1));
                const int x0 = int(fx), y0 = int(fy), x1 = std::min(x0 + 1, im.w - 1), y1 = std::min(y0 + 1, im.h - 1);
                const float u = fx - x0, v = fy - y0;
                const size_t at[4] = {(size_t(y0) * im.w + x0) * 3, (size_t(y0) * im.w + x1) * 3, (size_t(y1) * im.w + x0) * 3, (size_t(y1) * im.w + x1) * 3};
                const float k[4] = {(1 - u) * (1 - v), u * (1 - v), (1 - u) * v, u * v};
                const float own[3] = {float(q.r), float(q.g), float(q.b)};
                const float grain = 1 + .030f * bumps(bx, by, 2.6f, 11, 1) + .026f * bumps(bx, by, 1.6f, 1.6f, 2) + .022f * bumps(bx, by, 9, 26, 3);
                unsigned char c[3];
                for (int n = 0; n < 3; ++n)
                {
                    float l = 0, d = 0;
                    for (int i = 0; i < 4; ++i)
                        l += k[i] * low[at[i] + n], d += k[i] * lost[at[i] + n];
                    const float z = own[n] + .45f * d + .7f * (own[n] - l), g = float(mean[n]);
                    c[n] = static_cast<unsigned char>(std::clamp(((z - g) * 1.12f + g * 1.03f) * grain + .5f, 0.f, 255.f));
                }
                out[size_t(y) * W + x] = Color{c[0], c[1], c[2], q.a};
            }
        return saveSheet(out, W, H, outFile);
    }

    bool make(std::ifstream &f, uint64_t start, const Sheet &s, const fs::path &layerFile, const fs::path &outFile)
    {
        Pixels im;
        if (!picture(f, start, s, im))
        {
            std::printf("[sor] sheets: %s is not on this disc as expected: left as it is\n", s.name.c_str());
            return false;
        }
        if (s.menu)
            return menuPicture(f, start, s, outFile);
        for (const Box &b : s.boxes)
            if (b.op == 'C')
                clean(im, b);
            else
                for (int y = b.y; y < b.y + b.h; ++y)
                    std::fill_n(im.p.begin() + size_t(y) * im.w + b.x, b.w, Color{0, 0, 0, 0});
        const std::vector<Color> *fine = sharp(f, start, s);
        const std::string bytes = readText(layerFile);
        Image layer = LoadImageFromMemory(".png", reinterpret_cast<const unsigned char *>(bytes.data()), int(bytes.size()));
        const int W = im.w * kScale, H = im.h * kScale;
        if (!layer.data || layer.width != W || layer.height != H)
        {
            UnloadImage(layer);
            std::printf("[sor] sheets: the layer of %s cannot be read\n", s.name.c_str());
            return false;
        }
        ImageFormat(&layer, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        const Color *l = static_cast<const Color *>(layer.data);
        std::vector<Color> out(size_t(W) * H);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {   // bilinear, as the video card draws the small picture, the colour weighted by the alpha
                const float fx = std::clamp((x + .5f) / kScale - .5f, 0.f, float(im.w - 1)), fy = std::clamp((y + .5f) / kScale - .5f, 0.f, float(im.h - 1));
                const int x0 = int(fx), y0 = int(fy), x1 = std::min(x0 + 1, im.w - 1), y1 = std::min(y0 + 1, im.h - 1);
                const float u = fx - x0, v = fy - y0;
                const Color *c[4] = {&im.p[size_t(y0) * im.w + x0], &im.p[size_t(y0) * im.w + x1], &im.p[size_t(y1) * im.w + x0], &im.p[size_t(y1) * im.w + x1]};
                const float k[4] = {(1 - u) * (1 - v), u * (1 - v), (1 - u) * v, u * v};
                float a = 0, r = 0, g = 0, b = 0;
                for (int i = 0; i < 4; ++i)
                {
                    const float q = k[i] * c[i]->a;
                    a += q, r += q * c[i]->r, g += q * c[i]->g, b += q * c[i]->b;
                }
                if (fine)
                {
                    const Color &q = (*fine)[(size_t(s.y) * kScale + y) * s.aw * kScale + s.x * kScale + x];
                    a = q.a;
                    for (const Box &e : s.boxes)
                        if (e.op == 'R' && x >= e.x * kScale && x < (e.x + e.w) * kScale && y >= e.y * kScale && y < (e.y + e.h) * kScale)
                            a = 0;
                    r = a * q.r, g = a * q.g, b = a * q.b;
                }
                const Color &t = l[size_t(y) * W + x]; // ours over it
                const float ta = std::min<float>(t.a, 128), keep = 1 - ta / 128;
                r = r * keep + ta * t.r, g = g * keep + ta * t.g, b = b * keep + ta * t.b, a = a * keep + ta;
                auto byte = [](float z) { return static_cast<unsigned char>(std::clamp(int(z + .5f), 0, 255)); };
                out[size_t(y) * W + x] = a > .01f ? Color{byte(r / a), byte(g / a), byte(b / a), byte(a)} : Color{0, 0, 0, 0};
            }
        UnloadImage(layer);
        return saveSheet(out, W, H, outFile);
    }
}

static void makeSheets(const std::string &disc)
{
    if (const char *mods = std::getenv("SORGS_MODS"); (mods && *mods == '0') || disc.empty())
        return;
    try
    {
        const fs::path tex = fs::u8path(sorCartellaGioco()) / "textures" / kSerial, from = tex / "sheets";
        const std::string text = readText(from / "sheets.txt");
        const std::vector<Sheet> sheets = parse(text);
        if (sheets.empty())
            return;
        const fs::path packs = tex / "replacements", to = packs / "0-from-your-disc";
        std::set<std::string> wanted, others;
        for (const Sheet &s : sheets)
            wanted.insert(s.name);
        std::error_code ec;
        for (fs::recursive_directory_iterator it(packs, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
        {
            const std::u8string n = it->path().filename().u8string();
            std::string name(n.begin(), n.end());
            for (char &c : name) // a pack may write .PNG: the same file for Windows and for sor-gs.dll
                c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
            if (it->is_directory(ec))
            {
                if (name[0] == '_' || it->path() == to) // switched off, or ours
                    it.disable_recursion_pending();
            }
            else if (wanted.count(name))
                others.insert(name);
        }
        for (const std::string &n : others) // the HUD sheets, 256 x 256 with the paper of the talks
            for (const Sheet &x : sheets)
                if (x.name == n && x.w == 256 && x.h == 256 && x.name.find("-0000221b.png") != std::string::npos)
                    g_lightPaper = true;
        fs::create_directories(to, ec);
        std::error_code c1, c2;
        if (fs::canonical(to, c1) != fs::canonical(packs, c2) / "0-from-your-disc" || c1 || c2)
        {   // a link to another folder: its pictures are not ours to delete
            std::printf("[sor] sheets: 0-from-your-disc is not a folder of the game: the game's own words stay\n");
            std::fflush(stdout);
            return;
        }
        // made from this disc, these layers and skies, without the pictures a pack has: anything else, everything again
        const fs::path image = fs::u8path(disc), skies = tex.parent_path() / "new-skies";
        std::string mark = "menu-v2\n" + text + "disc " + disc + " " + stamp(image) + " " + (image.extension() == ".index" ? stamp(image.parent_path() / "IMAGE0.IMG") : "") + "\n" +
                           "upscale " + stamp(fs::u8path(sorCartellaGioco()) / "resources" / "upscale-x4.bin") + "\n";
        for (const Sheet &x : sheets)
            mark += x.name + " " + (others.count(x.name) ? "pack" : stamp((x.whole ? skies : from) / x.name)) + "\n";
        const bool fresh = readText(to / "made-from.txt") == mark;
        if (!fresh)
        {   // a folder that cannot be written: nothing is tried
            std::ofstream test(to / "made-from.txt", std::ios::binary | std::ios::trunc);
            if (!(test << "not finished\n") || (test.close(), test.fail()))
            {
                std::printf("[sor] sheets: the textures folder cannot be written: the game's own words stay\n");
                std::fflush(stdout);
                return;
            }
            std::vector<fs::path> old; // the folder is only ours: also pictures of an older version go
            for (fs::directory_iterator it(to, ec), end; !ec && it != end; it.increment(ec))
                if (it->path().extension() == ".png" || it->path().extension() == ".part")
                    old.push_back(it->path());
            g_retry = g_retry || ec;
            for (const fs::path &p : old)
            {
                std::error_code e;
                fs::remove(p, e);
                g_retry = g_retry || e; // in use: again at the next start
            }
        }
        std::ifstream f;
        uint64_t start = 0;
        bool opened = false, disk = false;
        int made = 0, failed = 0, kept = 0;
        for (const Sheet &s : sheets)
        {
            const fs::path out = to / s.name;
            if (others.count(s.name))
                ++kept;
            if (others.count(s.name) || fresh)
                continue;
            waitPage(size_t(&s - sheets.data()), sheets.size());
            if (s.whole)
            {
                const fs::path mine = skies / s.name, half = fs::path(out).concat(".part");
                std::error_code e;
                if (!fs::exists(mine, e))
                    continue;
                if (fs::copy_file(mine, half, fs::copy_options::overwrite_existing, e) && !e)
                    fs::rename(half, out, e);
                if (e)
                {
                    fs::remove(half, ec);
                    g_retry = true;
                }
                e ? ++failed : ++made;
                continue;
            }
            if (!opened)
            {
                opened = true;
                disk = openArchive(disc, f, start);
                if (!disk)
                    std::printf("[sor] sheets: IMAGE0.IMG not found on the disc: the game's own words stay\n");
            }
            if (!disk)
            {
                ++failed;
                continue;
            }
            make(f, start, s, from / s.name, out) ? ++made : ++failed;
        }
        if (!fresh && !g_retry)
        {
            std::ofstream o(to / "made-from.txt", std::ios::binary | std::ios::trunc);
            o << mark; // also when a picture is not on this disc: not looked for again at every start
        }
        std::printf("[sor] sheets: %zu pictures, %d made, %d not made, %d left to a texture pack\n", sheets.size(), made, failed, kept);
    }
    catch (const std::exception &e)
    {
        std::printf("[sor] sheets: %s\n", e.what());
    }
    std::fflush(stdout);
}

// main_sor.cpp, once the disc is chosen and before the game (and sor-gs.dll, which lists the replacements) starts.
void sorFogliAllAvvio(const std::string &disc)
{
    makeSheets(disc);
    // The lock-on dot and its hit lines are drawn directly as untextured geometry in main_sor.cpp (sorMarkerEnd),
    // independent of texture packs and per-area HUD hashes; only SORGS_LOCKON=0 turns it off.
    const char *env = std::getenv("SORGS_LOCKON");
    const bool dot = !(env && *env == '0');
    std::printf("[sor] lock-on marker: %s\n", dot ? "the dot" : "the game's own");
    std::fflush(stdout);
}

// The talks' letters: brown on a pack's light paper, white on the game's own dark one (main_sor.cpp).
bool sorCartaChiara() { return g_lightPaper; }
