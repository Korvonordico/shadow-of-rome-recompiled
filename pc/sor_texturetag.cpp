// Texture tags (texture-tag, 19/11/2026): which part of the game draws each texture, so that whoever makes a texture
// mod finds every texture already sorted by what really uses it (characters, weapons, scenery, HUD, menus, effects).
//
// On only with SAVE TEXTURES (SORGS_TEXDUMP=1, the launcher's MODS page, off by default) or SOR_TEXTAG=1 (tests).
// Off: nothing is installed, the game runs exactly as before (the GS keeps a null pointer, see below).
// On, it writes next to PCSX2's dumps, in textures\<serial>\texture-tags\ (beside sor.exe):
//   tags.tsv   one line for each texture content and each part of the game that used it (appended, never cleared;
//              a "#session <date>" line marks each start of the game)
//   img\<content>.png  the texture as the game drew it (decoded from the VRAM copy the port keeps), once per content:
//              mods/texture-tag.py matches these pictures with PCSX2's dumps (whose names are hashes of the data,
//              with no VRAM address) and writes the new texture-list.tsv. Disc content: never into the repo or a package.
// How it knows who draws a texture (the game's own data, DWARF of the PAL executable):
//   - actors (Work_man 0x4E69E0, the lists of the F10 actor list, pc/sor_attori.cpp): each actor holds its model at
//     +0x50 (classMODEL_BASE): +0x78 mpMod (MOD_HEAD: +0x04 Tex_num), +0x8C mpTex_handle = Tex_num TEX_INFO of 24
//     bytes, +0x00 the TEX0 the GS gets. List 0 player, 1 people, 2 fighters, 4 weapons, 8 objects.
//   - 2D pictures: classANM_SPR::spr_gp_disp (0x334C00) is called by every HUD and menu routine (its caller tells which)
//     and hands the texture to Spr_trans_sub (0x335B90: a0 the TEX_INFO array, a1 the texture number).
//   - classTEX_HANDLE::get_tex0 (0x12EA90: a0 TEX_INFO array, a1 number, a2 palette): the caller tells who asks
//     (particles, shadows, the specular shine, the 2D ordering table...); mods/texture-tag.py names the caller.
//   - models (job texture-tag2): classMODEL::v_work_malloc (0x151580, a0 = the model) builds the model's draw setup and
//     asks get_tex0 (through get_env_work 0x151130 and set_group_env_plus_def 0x150E70) for the TEX0 of every
//     material: those textures belong to that model, and the model belongs to the actor that holds it at +0x50
//     ("model|<address>|<caller>" until the actor walk finds it, then the actor's name). The texture set_group_env_plus_def
//     asks for is the shine map laid over the model (the same two soft spots for every model): "shine|<actor>".
//   - every textured draw reaches the port's GS (ps2recomp gs_frontend.cpp, g_sorTexTagDraw): the TEX0 in use is
//     matched with the TEX0 values above. Owners are kept for the whole area (forgotten when the area changes, except
//     the ones claimed while the new area was loading). A draw nobody claimed that reads a part of the VRAM the game
//     has drawn into (the screen, the depth, the work buffers of the screen effects) is a copy of the screen
//     ("screen|<page>": one line, no picture); any other draw nobody claimed is written as "none" (3d or 2d).
//   - claims.tsv (debug, same folder): every claim once (owner, TEX0, area, frame), the models found, area changes.
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "runtime/gs/gs_frontend.h"
#include "raylib.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "sor_indirizzi.h"

extern void (*g_sorTexTagDraw)(const GS &gs, const GSContext &ctx, const GSPrimReg &prim, const GSTexaReg &texa,
                               const GSTexClutReg &texclut); // ps2recomp gs_frontend.cpp
extern std::atomic<uint32_t> g_sorTexTagGen;
extern "C" __declspec(dllimport) unsigned long __stdcall GetModuleFileNameW(void *, wchar_t *, unsigned long);

#if !defined(SOR_REGION_USA)
namespace
{
    const uint32_t kSwap = 0x1E92D0u;        // classSYSTEM::wbuf_swap, once per frame
    const uint32_t kWorkMan = 0x4E69E0u;     // classWORK_MAN Work_man: 16 list heads, node = {next, actor}
    const uint32_t kArea = 0x4BE2E8u;        // ushort area
    const uint32_t kGetTex0 = 0x12EA90u;     // classTEX_HANDLE::get_tex0
    const uint32_t kSprGpDisp = 0x334C00u;   // classANM_SPR::spr_gp_disp
    const uint32_t kSprTransSub = 0x335B90u; // Spr_trans_sub(classTEX_HANDLE*, uchar, uchar, ...)
    const uint32_t kOtTagMake = 0x133960u, kOtTagMakeEnd = 0x137850u; // classPRIM_OT::draw_tag_make (2D, later)
    const uint32_t kVWorkMalloc = 0x151580u; // classMODEL::v_work_malloc (a0 = the model)
    const uint32_t kModelEnvLo = 0x150E70u, kModelEnvHi = 0x151578u; // set_group_env_plus_def .. get_env_work (ra)
    const uint32_t kShineHi = 0x150FD8u; // set_group_env_plus_def ends here: its texture is the shine laid over a model
    const int kLists = 16, kMaxNodes = 600;
    const uint32_t kLoadGrace = 900; // frames before an area change whose claims survive it (the new area loading)

    PS2Runtime::RecompiledFunction g_swap = nullptr, g_getTex0 = nullptr, g_sprGpDisp = nullptr,
                                   g_sprTransSub = nullptr, g_vWorkMalloc = nullptr;
    std::atomic<uint32_t> g_frame{0};
    std::atomic<uint32_t> g_area{0xFFFFu};
    uint32_t g_sprCaller = 0;               // the routine that called spr_gp_disp, while it runs (game thread only)
    uint32_t g_curModel = 0, g_curModelRa = 0; // the model in v_work_malloc and who called it (game thread only)

    std::mutex g_mx;
    struct Owner
    {
        std::string what;
        uint32_t frame = 0;
        uint32_t model = 0; // the model address for "model|" owners (named when the actor walk finds its actor)
        uint16_t area = 0;  // the area the claim was made in
        bool shine = false; // the model's shine map (named "shine|<actor>")
    };
    std::unordered_map<uint64_t, std::vector<Owner>> g_exact; // TEX0 without TCC/TFX/CLD -> owners
    std::unordered_map<uint64_t, std::vector<Owner>> g_loose; // TBP0, PSM, TW, TH -> owners (palette changes)
    std::unordered_map<uint64_t, uint32_t> g_sprOwner;        // (TEX_INFO array << 8 | number) -> caller of spr_gp_disp
    std::unordered_map<uint64_t, uint64_t> g_probeToContent;  // cheap key of a texture state -> content hash
    std::unordered_map<uint32_t, std::string> g_modelName;   // model address (actor + 0x50) -> the actor's owner name
    std::unordered_set<uint32_t> g_modelsClaimed;             // models seen in v_work_malloc
    std::unordered_set<uint64_t> g_contentSaved, g_pairWritten, g_claimWritten;
    std::filesystem::path g_dir;
    std::FILE *g_tsv = nullptr, *g_claims = nullptr;
    uint64_t g_lines = 0, g_pictures = 0, g_claimLines = 0;
    // the parts of the VRAM the game drew into in this area (GS thread only): frame, depth, screen effect buffers
    struct Target
    {
        uint32_t lo, hi;
    };
    std::vector<Target> g_targets;
    uint32_t g_targetsArea = 0xFFFFu;

    uint8_t *at(uint8_t *rdram, uint32_t a) { return rdram + (a & PS2_RAM_MASK); }
    uint32_t rd32(uint8_t *rdram, uint32_t a)
    {
        uint32_t v;
        std::memcpy(&v, at(rdram, a), 4);
        return v;
    }
    uint64_t rd64(uint8_t *rdram, uint32_t a)
    {
        uint64_t v;
        std::memcpy(&v, at(rdram, a), 8);
        return v;
    }
    bool okPtr(uint32_t p) { return p > 0x100000u && p < 0x2000000u - 0x600u && (p & 3u) == 0; }

    bool okPsm(uint32_t psm)
    {
        switch (psm)
        {
        case 0x00: case 0x01: case 0x02: case 0x0A: case 0x13: case 0x14: case 0x1B: case 0x24: case 0x2C:
            return true;
        default:
            return false;
        }
    }
    // A TEX0 that can be real: known pixel format, at most 1024x1024, inside the 4 MB of VRAM.
    bool okTex0(uint64_t t)
    {
        const uint32_t tbp = t & 0x3FFFu, psm = (t >> 20) & 0x3Fu, tw = (t >> 26) & 0xFu, th = (t >> 30) & 0xFu;
        return t != 0 && okPsm(psm) && tw <= 10 && th <= 10 && tbp < 0x4000u;
    }
    const uint64_t kExactMask = 0x1FFFFFE3FFFFFFFFull & ~(0x7ull << 34); // TBP0 TBW PSM TW TH, CBP CPSM CSM CSA
    uint64_t exactKey(uint64_t t) { return t & kExactMask; }
    uint64_t looseKey(uint64_t t) { return t & 0x3FFF03FFFull & ~(0x3Full << 14); } // TBP0 PSM TW TH

    std::string hex(uint64_t v)
    {
        char b[24];
        std::snprintf(b, sizeof(b), "%llx", static_cast<unsigned long long>(v));
        return b;
    }
    uint16_t areaNow(uint8_t *rdram) { return static_cast<uint16_t>(rd32(rdram, kArea) & 0xFFFFu); }

    // debug table claims.tsv (under g_mx): what the game handed out, so a draw nobody claimed can be checked
    void claimLine(const char *kind, const std::string &a, const std::string &b, uint32_t area, uint32_t frame)
    {
        if (!g_claims || g_claimLines > 200000)
            return;
        std::fprintf(g_claims, "%s\t%s\t%s\t%03x\t%u\n", kind, a.c_str(), b.c_str(), area, frame);
        ++g_claimLines;
    }

    void addOwner(std::unordered_map<uint64_t, std::vector<Owner>> &m, uint64_t key, const Owner &n)
    {
        std::vector<Owner> &v = m[key];
        for (Owner &o : v)
            if (o.what == n.what)
            {
                o.frame = n.frame;
                o.area = n.area;
                return;
            }
        if (v.size() < 16)
            v.push_back(n);
    }
    void claim(uint8_t *rdram, uint64_t tex0, const std::string &what, bool exactToo, uint32_t model = 0,
               bool shine = false)
    {
        if (!okTex0(tex0))
            return;
        Owner n{what, g_frame.load(std::memory_order_relaxed), model, areaNow(rdram), shine};
        std::lock_guard<std::mutex> lk(g_mx);
        if (exactToo)
            addOwner(g_exact, exactKey(tex0), n);
        addOwner(g_loose, looseKey(tex0), n);
        if (g_claimWritten.insert(std::hash<std::string>{}(what) ^ (tex0 * 0x9E3779B97F4A7C15ull) ^ n.area).second)
            claimLine("claim", what, hex(tex0), n.area, n.frame);
    }

    // A new area: the owners of the old one are forgotten (its VRAM is reused), except the claims of the last
    // kLoadGrace frames (the new area's models may be set up before the area number changes).
    void newArea(uint16_t area, uint32_t f)
    {
        std::lock_guard<std::mutex> lk(g_mx);
        uint32_t kept = 0, dropped = 0;
        for (auto *m : {&g_exact, &g_loose})
            for (auto it = m->begin(); it != m->end();)
            {
                std::vector<Owner> &v = it->second;
                for (size_t i = 0; i < v.size();)
                    if (v[i].area != area && f - v[i].frame > kLoadGrace)
                    {
                        v.erase(v.begin() + static_cast<std::ptrdiff_t>(i));
                        ++dropped;
                    }
                    else
                    {
                        ++i;
                        ++kept;
                    }
                it = v.empty() ? m->erase(it) : std::next(it);
            }
        g_modelName.clear();
        claimLine("area", hex(area), "kept " + std::to_string(kept) + ", dropped " + std::to_string(dropped), area, f);
    }

    // Every actor of the 16 lists: the textures of its model belong to it.
    void claimActors(uint8_t *rdram)
    {
        std::unordered_set<uint32_t> seen;
        for (int li = 0; li < kLists; ++li)
        {
            uint32_t node = rd32(rdram, kWorkMan + 4u * static_cast<uint32_t>(li));
            for (int n = 0; n < kMaxNodes && okPtr(node); ++n)
            {
                const uint32_t actor = rd32(rdram, node + 4);
                node = rd32(rdram, node);
                if (!okPtr(actor) || !seen.insert(actor).second)
                    continue;
                const uint8_t *c = at(rdram, actor);
                const uint8_t group = c[1], id = c[2];
                const uint32_t mod = rd32(rdram, actor + 0x50u + 0x78u), tex = rd32(rdram, actor + 0x50u + 0x8Cu);
                if (!okPtr(mod) || !okPtr(tex))
                    continue;
                const uint32_t num = *at(rdram, mod + 4u);
                if (num == 0 || num > 64)
                    continue;
                char what[64];
                switch (group)
                {
                case 0: std::snprintf(what, sizeof(what), "actor|player|Pl%02x", id); break;
                case 1: std::snprintf(what, sizeof(what), "actor|person|Npc%02x", id); break;
                case 2: std::snprintf(what, sizeof(what), "actor|fighter|Em%02x", id); break;
                case 4: std::snprintf(what, sizeof(what), "actor|weapon|Wp%02x", id); break;
                case 8: std::snprintf(what, sizeof(what), "actor|object|Om%02x", id); break;
                default: std::snprintf(what, sizeof(what), "actor|group%u|%02x", group, id); break;
                }
                {
                    // the model inside the actor: its v_work_malloc claims are this actor's
                    const uint32_t model = actor + 0x50u;
                    std::lock_guard<std::mutex> lk(g_mx);
                    auto it = g_modelName.find(model);
                    if (it == g_modelName.end() || it->second != what)
                    {
                        g_modelName[model] = what;
                        if (g_modelsClaimed.count(model))
                            claimLine("model", hex(model), what, areaNow(rdram), g_frame.load());
                    }
                }
                for (uint32_t i = 0; i < num; ++i)
                    claim(rdram, rd64(rdram, tex + 24u * i), what, true);
            }
        }
    }

    void tagSwap(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        if (ctx->pc == kSwap)
        {
            const uint32_t f = g_frame.fetch_add(1u, std::memory_order_relaxed) + 1u;
            const uint16_t area = areaNow(rdram);
            if (area != g_area.load(std::memory_order_relaxed))
            {
                newArea(area, f);
                g_area.store(area, std::memory_order_relaxed);
                claimActors(rdram);
            }
            if ((f % 10u) == 0u)
                claimActors(rdram);
            if ((f % 500u) == 0u)
            {
                std::lock_guard<std::mutex> lk(g_mx);
                if (g_tsv)
                    std::fflush(g_tsv);
                if (g_claims)
                    std::fflush(g_claims);
            }
        }
        g_swap(rdram, ctx, rt);
    }

    void tagVWorkMalloc(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        const uint32_t prevModel = g_curModel, prevRa = g_curModelRa;
        if (ctx->pc == kVWorkMalloc)
        {
            g_curModel = GPR_U32(ctx, 4);
            g_curModelRa = GPR_U32(ctx, 31);
            std::lock_guard<std::mutex> lk(g_mx);
            if (g_modelsClaimed.insert(g_curModel).second)
            {
                auto it = g_modelName.find(g_curModel);
                claimLine("malloc", hex(g_curModel), hex(g_curModelRa) + (it != g_modelName.end() ? " " + it->second : ""),
                          areaNow(rdram), g_frame.load());
            }
        }
        g_vWorkMalloc(rdram, ctx, rt);
        g_curModel = prevModel;
        g_curModelRa = prevRa;
    }

    void tagSprGpDisp(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        const uint32_t prev = g_sprCaller;
        if (ctx->pc == kSprGpDisp)
            g_sprCaller = GPR_U32(ctx, 31);
        g_sprGpDisp(rdram, ctx, rt);
        g_sprCaller = prev;
    }

    void tagSprTransSub(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        if (ctx->pc == kSprTransSub)
        {
            const uint32_t arr = GPR_U32(ctx, 4), num = GPR_U32(ctx, 5) & 0xFFu, pal = GPR_U32(ctx, 6) & 0xFFu;
            if (okPtr(arr))
            {
                {
                    std::lock_guard<std::mutex> lk(g_mx);
                    g_sprOwner[(static_cast<uint64_t>(arr) << 8) | num] = g_sprCaller;
                }
                claim(rdram, rd64(rdram, arr + 24u * num), "2d|" + hex(g_sprCaller), pal == 0);
            }
        }
        g_sprTransSub(rdram, ctx, rt);
    }

    void tagGetTex0(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        const bool mine = ctx->pc == kGetTex0;
        const uint32_t ra = GPR_U32(ctx, 31), arr = GPR_U32(ctx, 4), num = GPR_U32(ctx, 5) & 0xFFu;
        g_getTex0(rdram, ctx, rt);
        if (!mine)
            return;
        const uint64_t tex0 = GPR_U64(ctx, 2);
        if (ra >= kOtTagMake && ra < kOtTagMakeEnd) // a 2D picture queued earlier by spr_gp_disp
        {
            uint32_t caller = 0;
            {
                std::lock_guard<std::mutex> lk(g_mx);
                auto it = g_sprOwner.find((static_cast<uint64_t>(arr) << 8) | num);
                if (it != g_sprOwner.end())
                    caller = it->second;
            }
            claim(rdram, tex0, caller ? "2d|" + hex(caller) : std::string("2d|ot"), true);
        }
        else if (g_curModel && ra >= kModelEnvLo && ra < kModelEnvHi) // a material of the model in v_work_malloc
        {
            const bool shine = ra < kShineHi; // set_group_env_plus_def: the shine map (the same few for every model)
            claim(rdram, tex0, std::string(shine ? "shine|" : "") + "model|" + hex(g_curModel) + "|" + hex(g_curModelRa),
                  true, g_curModel, shine);
        }
        else
            claim(rdram, tex0, "tex0|" + hex(ra), true);
    }

    // ---- the GS side: called at every textured draw while the tags are on ----

    uint32_t expand16(uint32_t v, const GSTexaReg &texa)
    {
        const uint32_t r = (v & 0x1Fu) << 3, g = ((v >> 5) & 0x1Fu) << 3, b = ((v >> 10) & 0x1Fu) << 3;
        const uint32_t a = (v & 0x8000u) ? texa.ta1 : ((texa.aem && (v & 0x7FFFu) == 0) ? 0u : texa.ta0);
        return r | (g << 8) | (b << 16) | (a << 24);
    }
    uint32_t colour(uint32_t psm, uint32_t v, const GSTexaReg &texa)
    {
        switch (psm)
        {
        case 0x00: return v;
        case 0x01: return (v & 0xFFFFFFu) | (((texa.aem && (v & 0xFFFFFFu) == 0) ? 0u : texa.ta0) << 24);
        default: return expand16(v & 0xFFFFu, texa);
        }
    }
    bool paletted(uint32_t psm) { return psm == 0x13 || psm == 0x14 || psm == 0x1B || psm == 0x24 || psm == 0x2C; }
    bool fourBit(uint32_t psm) { return psm == 0x14 || psm == 0x24 || psm == 0x2C; }

    // The palette as the GS loads it from CBP (CSM1: 16 per row, bits 3 and 4 of the index swapped; CSM2: one row).
    void readClut(const GS &gs, const GSTex0Reg &t, const GSTexClutReg &tc, const GSTexaReg &texa, uint32_t *clut, uint32_t n)
    {
        for (uint32_t i = 0; i < n; ++i)
        {
            uint32_t x, y, bw = 1;
            if (t.csm == 0)
            {
                const uint32_t s = (i & ~0x18u) | ((i & 0x08u) << 1) | ((i & 0x10u) >> 1);
                x = s & 0xFu;
                y = s >> 4;
            }
            else
            {
                bw = tc.cbw ? tc.cbw : 1u;
                x = (static_cast<uint32_t>(tc.cou) << 4) + i;
                y = tc.cov;
            }
            clut[i] = colour(t.cpsm, gs.ReadVram(t.cpsm, t.cbp, bw, x, y), texa);
        }
    }

    uint64_t mix(uint64_t h, uint64_t v)
    {
        h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
        return h * 0xFF51AFD7ED558CCDull;
    }

    void writeLine(uint64_t content, const GSTex0Reg &t, uint64_t clamp, const GSTexaReg &texa, bool twoD,
                   const std::string &owner)
    {
        if (!g_tsv)
            return;
        std::fprintf(g_tsv, "%016llx\t%x\t%u\t%02x\t%u\t%u\t%x\t%02x\t%u\t%u\t%llx\t%u,%u,%u\t%s\t%u\t%03x\t%s\n",
                     static_cast<unsigned long long>(content), t.tbp0, t.tbw, t.psm, 1u << t.tw, 1u << t.th, t.cbp,
                     t.cpsm, t.csm, t.csa, static_cast<unsigned long long>(clamp), texa.ta0, texa.aem ? 1u : 0u,
                     texa.ta1, twoD ? "2d" : "3d", g_frame.load(std::memory_order_relaxed),
                     g_area.load(std::memory_order_relaxed), owner.c_str());
        ++g_lines;
    }

    // The VRAM a draw writes into (frame and depth buffer): a texture read from there is a copy of the screen.
    void noteTarget(uint32_t page, uint32_t fbw, uint32_t psm, uint32_t lines)
    {
        if (fbw == 0 || page >= 512u)
            return;
        const uint32_t pageH = (psm & 0x2u) ? 64u : 32u; // 16-bit pages are 64x64 pixels, 32-bit ones 64x32
        const uint32_t lo = page * 32u, hi = lo + fbw * ((lines + pageH - 1u) / pageH) * 32u;
        for (Target &r : g_targets)
            if (r.lo == lo)
            {
                if (hi > r.hi)
                    r.hi = hi;
                return;
            }
        if (g_targets.size() < 64)
            g_targets.push_back({lo, hi});
    }
    bool inTarget(uint32_t tbp)
    {
        for (const Target &r : g_targets)
            if (tbp >= r.lo && tbp < r.hi)
                return true;
        return false;
    }

    void tagDraw(const GS &gs, const GSContext &c, const GSPrimReg &p, const GSTexaReg &texa, const GSTexClutReg &tc)
    {
        const GSTex0Reg &t = c.tex0;
        {
            const uint32_t area = g_area.load(std::memory_order_relaxed);
            if (area != g_targetsArea)
            {
                g_targets.clear();
                g_targetsArea = area;
            }
            const uint32_t lines = static_cast<uint32_t>(c.scissor.y1) + 1u;
            if (c.frame.fbmsk != 0xFFFFFFFFu)
                noteTarget(c.frame.fbp, c.frame.fbw, c.frame.psm, lines);
            if (!c.zbuf.zmask)
                noteTarget(c.zbuf.zbp, c.frame.fbw, c.zbuf.psm, lines);
        }
        const uint64_t tex0 = static_cast<uint64_t>(t.tbp0 & 0x3FFFu) | (static_cast<uint64_t>(t.tbw & 0x3Fu) << 14) |
                              (static_cast<uint64_t>(t.psm & 0x3Fu) << 20) | (static_cast<uint64_t>(t.tw & 0xFu) << 26) |
                              (static_cast<uint64_t>(t.th & 0xFu) << 30) | (static_cast<uint64_t>(t.cbp & 0x3FFFu) << 37) |
                              (static_cast<uint64_t>(t.cpsm & 0xFu) << 51) | (static_cast<uint64_t>(t.csm & 1u) << 55) |
                              (static_cast<uint64_t>(t.csa & 0x1Fu) << 56);
        const bool twoD = p.fst || p.type == GS_PRIM_SPRITE;
        const uint64_t misc = static_cast<uint64_t>(texa.ta0) | (static_cast<uint64_t>(texa.ta1) << 8) |
                              (texa.aem ? 0x10000ull : 0) | (twoD ? 0x20000ull : 0) |
                              (static_cast<uint64_t>(g_sorTexTagGen.load(std::memory_order_relaxed)) << 32) |
                              (static_cast<uint64_t>(g_frame.load(std::memory_order_relaxed) / 50u) << 18);
        static thread_local uint64_t lastTex0 = ~0ull, lastClamp = ~0ull, lastMisc = ~0ull;
        if (tex0 == lastTex0 && c.clamp == lastClamp && misc == lastMisc)
            return; // the same texture as the draw before, nothing written into the VRAM since
        lastTex0 = tex0;
        lastClamp = c.clamp;
        lastMisc = misc;
        if (!okPsm(t.psm) || t.tw > 10 || t.th > 10)
            return;
        const uint32_t w = 1u << t.tw, h = 1u << t.th;
        // Who draws it: the TEX0 values the game handed out in this area (actors, models, 2D pictures, get_tex0 callers).
        std::vector<std::string> owners;
        {
            std::lock_guard<std::mutex> lk(g_mx);
            for (auto *m : {&g_exact, &g_loose})
            {
                auto it = m->find(m == &g_exact ? exactKey(tex0) : looseKey(tex0));
                if (it == m->end())
                    continue;
                for (const Owner &o : it->second)
                {
                    std::string what = o.what;
                    if (o.model)
                    {
                        auto mn = g_modelName.find(o.model);
                        if (mn != g_modelName.end())
                            what = (o.shine ? "shine|" : "") + mn->second;
                    }
                    bool dup = false;
                    for (const std::string &s : owners)
                        dup = dup || s == what;
                    if (!dup)
                        owners.push_back(what);
                }
            }
        }
        if (owners.empty() && inTarget(t.tbp0))
        {
            // a copy of the screen or of a screen effect buffer (new pixels every frame): one line for each place and
            // size in each area, no picture (PCSX2 does not dump these either)
            const uint64_t key = mix(mix(0x5C4EE4ull, tex0 & 0x3FFFFFFFFull), g_area.load(std::memory_order_relaxed));
            std::lock_guard<std::mutex> lk(g_mx);
            if (g_pairWritten.insert(key).second)
            {
                writeLine(0, t, c.clamp, texa, twoD, "screen|" + hex(t.tbp0 / 32u));
                if (g_tsv)
                    std::fflush(g_tsv);
            }
            return;
        }
        if (owners.empty())
            owners.push_back(twoD ? "none|2d" : "none|3d");
        const bool pal = paletted(t.psm);
        const uint32_t n = fourBit(t.psm) ? 16u : 256u;

        // Cheap key: the registers and a few texels and palette entries. Same key = same content as before.
        uint64_t probe = mix(mix(0x5EED, tex0), (static_cast<uint64_t>(texa.ta0) << 9) ^ texa.ta1 ^ (texa.aem ? 1u : 0u));
        for (uint32_t i = 0; i < 16; ++i)
        {
            const uint32_t x = ((i * 2u + 1u) * w / 32u + (i & 3u) * w / 4u) % w, y = ((i * 2u + 1u) * h) / 32u;
            probe = mix(probe, gs.ReadVram(t.psm, t.tbp0, t.tbw, x, y));
        }
        if (pal)
        {
            uint32_t clut[256];
            readClut(gs, t, tc, texa, clut, n);
            for (uint32_t i = 0; i < n; ++i)
                probe = mix(probe, clut[i]);
        }
        uint64_t content = 0;
        {
            std::lock_guard<std::mutex> lk(g_mx);
            auto it = g_probeToContent.find(probe);
            if (it != g_probeToContent.end())
                content = it->second;
        }
        std::vector<uint32_t> px;
        if (!content)
        {
            px.resize(static_cast<size_t>(w) * h);
            uint32_t clut[256] = {};
            if (pal)
                readClut(gs, t, tc, texa, clut, n);
            for (uint32_t y = 0; y < h; ++y)
                for (uint32_t x = 0; x < w; ++x)
                {
                    const uint32_t v = gs.ReadVram(t.psm, t.tbp0, t.tbw, x, y);
                    px[static_cast<size_t>(y) * w + x] = pal ? clut[v & (n - 1u)] : colour(t.psm, v, texa);
                }
            content = mix(mix(0xC0FFEE, w), h);
            for (uint32_t v : px)
                content = mix(content, v);
            if (!content)
                content = 1;
        }
        std::lock_guard<std::mutex> lk(g_mx);
        g_probeToContent[probe] = content;
        bool wrote = false;
        for (const std::string &o : owners)
        {
            const uint64_t pair = mix(content, std::hash<std::string>{}(o)) ^ (static_cast<uint64_t>(g_area.load()) << 48);
            if (!g_pairWritten.insert(pair).second)
                continue;
            writeLine(content, t, c.clamp, texa, twoD, o);
            wrote = true;
        }
        if (!px.empty() && g_contentSaved.insert(content).second)
        {
            char name[40];
            std::snprintf(name, sizeof(name), "%016llx.png", static_cast<unsigned long long>(content));
            const std::string path = (g_dir / "img" / name).string();
            Image im{px.data(), static_cast<int>(w), static_cast<int>(h), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            if (ExportImage(im, path.c_str()))
                ++g_pictures;
        }
        if (wrote && g_tsv)
            std::fflush(g_tsv); // the game may be closed hard: every line is on disk at once (lines are few)
    }

    bool tagsOn()
    {
        const char *td = std::getenv("SORGS_TEXDUMP");
        const char *tt = std::getenv("SOR_TEXTAG");
        if (tt && tt[0] == '0')
            return false;
        return (td && td[0] == '1') || (tt && tt[0] == '1');
    }

    bool hook(PS2Runtime &rt, uint32_t addr, PS2Runtime::RecompiledFunction &orig, PS2Runtime::RecompiledFunction mine)
    {
        orig = rt.lookupFunction(addr);
        if (!orig)
            return false;
        rt.registerFunction(addr, mine);
        return true;
    }
}

// The table is closed with the game (std::exit flushes open C files; this also writes the count in the log).
void sorTextureTagChiudi()
{
    std::lock_guard<std::mutex> lk(g_mx);
    if (g_claims)
        std::fclose(g_claims);
    g_claims = nullptr;
    if (!g_tsv)
        return;
    std::fclose(g_tsv);
    g_tsv = nullptr;
    std::printf("[sor] texture tags: %llu lines, %llu pictures written\n", static_cast<unsigned long long>(g_lines),
                static_cast<unsigned long long>(g_pictures));
    std::fflush(stdout);
}

// Called once after loadELF (pc/main_sor.cpp), after the other hooks on wbuf_swap (it chains them).
void sorTextureTagInstalla(PS2Runtime &rt)
{
    if (!tagsOn())
    {
        std::printf("[sor] texture tags: off (launcher: MODS, SAVE TEXTURES)\n");
        std::fflush(stdout);
        return;
    }
    wchar_t exe[1024] = {};
    const unsigned long len = GetModuleFileNameW(nullptr, exe, 1024);
    std::filesystem::path base = len ? std::filesystem::path(exe).parent_path() : std::filesystem::current_path();
    g_dir = base / "textures" / SOR_DISC_SERIAL / "texture-tags";
    std::error_code ec;
    std::filesystem::create_directories(g_dir / "img", ec);
    const std::filesystem::path tsv = g_dir / "tags.tsv";
    const bool fresh = !std::filesystem::exists(tsv, ec);
    g_tsv = _wfopen(tsv.wstring().c_str(), L"ab");
    if (!g_tsv)
    {
        std::printf("[sor] texture tags: cannot write %s, they stay off\n", tsv.string().c_str());
        std::fflush(stdout);
        return;
    }
    if (fresh)
        std::fprintf(g_tsv, "content\ttbp0\ttbw\tpsm\twidth\theight\tcbp\tcpsm\tcsm\tcsa\tclamp\ttexa\tdraw\tframe\tarea\towner\n");
    {
        // one marker line per game session (mods/texture-tag.py --last reads only the last session)
        const std::time_t now = std::time(nullptr);
        char when[32] = "?";
        if (const std::tm *tmv = std::localtime(&now)) // once, at the start: no other thread uses it yet
            std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", tmv);
        std::fprintf(g_tsv, "#session\t%s\n", when);
        std::fflush(g_tsv);
    }
    // debug table of this session (rewritten at each start): what the game handed out
    g_claims = _wfopen((g_dir / "claims.tsv").wstring().c_str(), L"wb");
    if (g_claims)
        std::fprintf(g_claims, "kind\twhat\tvalue\tarea\tframe\n");
    const bool ok = hook(rt, kSwap, g_swap, tagSwap) && hook(rt, kGetTex0, g_getTex0, tagGetTex0) &&
                    hook(rt, kSprGpDisp, g_sprGpDisp, tagSprGpDisp) &&
                    hook(rt, kSprTransSub, g_sprTransSub, tagSprTransSub) &&
                    hook(rt, kVWorkMalloc, g_vWorkMalloc, tagVWorkMalloc);
    if (!ok)
    {
        std::printf("[sor] texture tags: a game routine was not found, they stay off\n");
        std::fflush(stdout);
        std::lock_guard<std::mutex> lk(g_mx);
        std::fclose(g_tsv);
        g_tsv = nullptr;
        if (g_claims)
            std::fclose(g_claims);
        g_claims = nullptr;
        return;
    }
    g_sorTexTagDraw = tagDraw;
    std::atexit(sorTextureTagChiudi);
    std::printf("[sor] texture tags: on (SAVE TEXTURES), writing %s and the pictures in img\\\n", tsv.string().c_str());
    std::fflush(stdout);
}
#else
void sorTextureTagChiudi() {}
void sorTextureTagInstalla(PS2Runtime &)
{
    std::printf("[sor] texture tags: not in the American build yet (first arena of the European game only)\n");
    std::fflush(stdout);
}
#endif
