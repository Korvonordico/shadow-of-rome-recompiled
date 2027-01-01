// Pictures of the European disc replaced from the game folder's mods\oim (18/12/2026, chat 94; the picture catalog
// Catalog-EU-2 shows each one with its name).
//
// The game keeps its pictures as OIM3 blocks inside the compressed archives of IMAGE0/1/2.IMG. Right after the
// European decompressor (0x29FCC0) has unpacked a block, a single simple picture (one image, one palette, 8-bit
// format 19 or 4-bit format 20, pixels in plain order) is looked up by its id: the FNV-1a 64 of the whole decoded
// block, 16 lowercase hex digits.
//   mods\oim\<id>.png  a PNG of the same size: each pixel takes the nearest colour of the picture's own palette
//                      (the header and the palette stay as they are);
//   mods\oim\<id>.oim  the decoded block edited by hand: same size, header and palette; only the pixels are taken.
// Blocks with more pictures, or with the pixels in the GS memory order (byte 13), are not replaced (yet).
// European build only: the decompressor's address is the European one. MODS off (SORGS_MODS=0): nothing is replaced.
// The folder is listed once at the start: a new file counts from the next start, an edited one from its next load.
// SOR_OIM_TRACE=1: every decoded picture's id in the log, to find a picture's name.
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "raylib.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

std::string sorCartellaGioco(); // sor_disco.cpp: the game's folder

#if !defined(SOR_REGION_USA)
namespace
{
    namespace fs = std::filesystem;

    const uint32_t kDecodeEU = 0x29FCC0u; // the European decompressor of the archives' blocks
    PS2Runtime::RecompiledFunction g_decode = nullptr;
    fs::path g_folder;          // <game>\mods\oim
    std::set<std::string> g_ids; // the names found there at the start, without .png / .oim
    bool g_trace = false;

    // A PNG of the picture's size into its pixels: each pixel the nearest of the palette's colours (alpha counts most).
    bool applyPng(std::ifstream &file, uint8_t *p, unsigned palette, unsigned colors)
    {
        const auto size = std::streamoff(file.tellg());
        if (size < 33 || size > 32 * 1024 * 1024)
            return false;
        std::vector<unsigned char> bytes(static_cast<size_t>(size));
        if (!file.seekg(0).read(reinterpret_cast<char *>(bytes.data()), size) ||
            std::memcmp(bytes.data(), "\x89PNG\r\n\x1a\n\0\0\0\rIHDR", 16))
            return false;
        auto be = [&](int i) { return (uint32_t(bytes[i]) << 24) | (bytes[i + 1] << 16) | (bytes[i + 2] << 8) | bytes[i + 3]; };
        const unsigned w = 1u << p[24], h = 1u << p[25];
        if (be(16) != w || be(20) != h || palette <= 48)
            return false;
        Image im = LoadImageFromMemory(".png", bytes.data(), static_cast<int>(size));
        if (!im.data)
            return false;
        Color *rgba = (im.width == int(w) && im.height == int(h)) ? LoadImageColors(im) : nullptr;
        UnloadImage(im);
        if (!rgba)
            return false;
        struct Cleanup
        {
            Color *data;
            ~Cleanup() { UnloadImageColors(data); }
        } cleanup{rgba};
        const bool packed = colors == 64; // 4 bit: 16 colours, two pixels a byte
        Color table[256];
        for (unsigned i = 0; i < colors / 4; ++i)
        {   // 256 colours are stored in the PS2's CSM1 order: entries 8-15 and 16-23 of each 32 swapped
            const unsigned j = packed ? i : ((i & 231) | ((i & 8) << 1) | ((i & 16) >> 1));
            const uint8_t *q = p + palette + j * 4;
            table[i] = {q[0], q[1], q[2], static_cast<unsigned char>(std::min(255, 2 * q[3]))}; // PS2 alpha 0-128
        }
        std::vector<uint8_t> result(palette - 48, 0);
        for (unsigned k = 0; k < w * h; ++k)
        {
            const Color a = rgba[k];
            unsigned best = 0;
            int error = 1000000;
            for (unsigned i = 0; i < colors / 4; ++i)
            {
                const Color b = table[i];
                const int dr = a.r - b.r, dg = a.g - b.g, db = a.b - b.b, da = a.a - b.a;
                const int score = da * da * 3 + (dr * dr + dg * dg + db * db) * a.a / 255;
                if (score < error)
                {
                    error = score;
                    best = i;
                    if (!score)
                        break;
                }
            }
            if (packed)
                result[k / 2] |= best << ((k & 1) * 4);
            else
                result[k] = static_cast<uint8_t>(best);
        }
        std::memcpy(p + 48, result.data(), result.size());
        return true;
    }

    // The decompressor (a1 = where it writes), then the block it wrote (it ends at t0) if it is a picture.
    void decode(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        const uint32_t dest = GPR_U32(ctx, 5);
        g_decode(rdram, ctx, rt);
        if (g_ids.empty() && !g_trace)
            return;
        const uint32_t end = GPR_U32(ctx, 8);
        if (dest >= 0x2000000u || end > 0x2000000u || end <= dest || end - dest < 48)
            return;
        uint8_t *p = rdram + dest;
        if (std::memcmp(p, "OIM3", 4))
            return;
        uint32_t n = 0;
        std::memcpy(&n, p + 4, 4);
        if (n != end - dest)
            return;
        uint64_t id = 14695981039346656037ULL; // FNV-1a 64
        for (uint32_t j = 0; j < n; j++)
            id = (id ^ p[j]) * 1099511628211ULL;
        char name[20];
        std::snprintf(name, sizeof(name), "%016llx", static_cast<unsigned long long>(id));
        if (g_trace)
            std::fprintf(stderr, "[oim] %s.oim size=%u layers=%d format=%d\n", name, n, p[11], p[26]);
        if (!g_ids.count(name))
            return;
        if (const char *mods = std::getenv("SORGS_MODS"); mods && mods[0] == '0')
            return;
        // one image, one palette, 8 or 4 bit, at most 4096 x 4096, pixels in plain order
        if (p[11] != 1 || p[12] != 1 || (p[26] != 19 && p[26] != 20) || p[24] > 12 || p[25] > 12)
        {
            std::fprintf(stderr, "[oim] %s: this kind of picture cannot be replaced yet\n", name);
            return;
        }
        unsigned pixels = 1u << (p[24] + p[25]);
        uint32_t start, len, palette;
        std::memcpy(&start, p + 16, 4);
        std::memcpy(&len, p + 20, 4);
        std::memcpy(&palette, p + 32, 4);
        if (p[26] == 20)
            pixels /= 2;
        const unsigned colors = p[26] == 20 ? 64 : 1024;
        if (start != 48 || len != pixels || palette != 48 + pixels || n != palette + colors)
        {
            std::fprintf(stderr, "[oim] %s: this kind of picture cannot be replaced yet\n", name);
            return;
        }
        try
        {
            std::ifstream png(g_folder / (std::string(name) + ".png"), std::ios::binary | std::ios::ate);
            if (png)
            {
                const bool ok = applyPng(png, p, palette, colors);
                std::fprintf(stderr, "[oim] PNG %s %s.png\n", ok ? "loaded" : "rejected (not a PNG of the picture's size)", name);
                if (ok)
                    return;
            }
            std::ifstream f(g_folder / (std::string(name) + ".oim"), std::ios::binary | std::ios::ate);
            if (!f)
                return;
            std::vector<char> b(n);
            if (f.tellg() != std::streamoff(n) || !f.seekg(0).read(b.data(), n) || std::memcmp(b.data(), p, 48) ||
                std::memcmp(b.data() + palette, p + palette, colors))
            {
                std::fprintf(stderr, "[oim] rejected %s.oim (not the same size, header and palette)\n", name);
                return;
            }
            std::memcpy(p + 48, b.data() + 48, pixels);
            std::fprintf(stderr, "[oim] replaced %s.oim\n", name);
        }
        catch (...)
        {
            std::fprintf(stderr, "[oim] skipped %s\n", name);
        }
    }
}

// main_sor.cpp, after loadELF: the decompressor goes through decode().
void sorOimInstalla(PS2Runtime &rt)
{
    g_trace = std::getenv("SOR_OIM_TRACE") && std::getenv("SOR_OIM_TRACE")[0] == '1';
    const std::string game = sorCartellaGioco(); // UTF-8
    g_folder = fs::path(std::u8string(game.begin(), game.end())) / "mods" / "oim";
    std::error_code ec;
    for (fs::directory_iterator it(g_folder, ec), end; !ec && it != end; it.increment(ec))
    {
        try
        {
            const fs::path f = it->path();
            std::string ext = f.extension().string();
            for (char &c : ext)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            const std::string stem = f.stem().string();
            if ((ext == ".png" || ext == ".oim") && stem.size() == 16 &&
                stem.find_first_not_of("0123456789abcdef") == std::string::npos)
                g_ids.insert(stem);
        }
        catch (...) // a name Windows cannot give in this code page: not one of ours
        {
        }
    }
    if (g_ids.empty() && !g_trace)
        return; // nothing to replace: the game's own decompressor, untouched
    g_decode = rt.lookupFunction(kDecodeEU);
    if (!g_decode)
        return;
    rt.registerFunction(kDecodeEU, decode);
    std::printf("[sor] mods\\oim: %zu replacement pictures%s\n", g_ids.size(), g_trace ? " (SOR_OIM_TRACE: ids in the log)" : "");
    std::fflush(stdout);
}
#else
// The American disc: its decompressor's address is not known yet; no picture is replaced.
void sorOimInstalla(PS2Runtime &) {}
#endif
