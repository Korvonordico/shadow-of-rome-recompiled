// Avvio di Shadow of Rome (prova di fattibilita') con il runtime di PS2Recomp.
// Uso: sor.exe <SLES_529.50> [immagine.iso] [secondi]
// Come il main del runtime, piu':
// - l'immagine del disco: il lettore CD finto legge i settori direttamente dalla
//   ISO originale (sola lettura), senza estrarre i file;
// - un tempo massimo (default 60 s): poi il programma si chiude da solo (per le prove);
// - finestra nascosta, salvo SOR_FINESTRA=1 (per non disturbare chi usa il PC).
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "runtime/ee_scheduler.h"
#include "raylib.h"
#if defined(PS2X_ENABLE_DEBUG_UI)
#include "ps2_debug_panel.h" // PS2Recomp's "Runtime Debugger" (ImGui), only with SOR_DEBUG_PANEL=1
void sorPannelloSopraGs(bool pannelloAperto); // sor_profilo.cpp
#endif

// sor: il gioco non deve perdere il processore a favore dei programmi in sottofondo (windows.h non puo'
// stare insieme a raylib.h: qui bastano queste due dichiarazioni).
extern "C" __declspec(dllimport) void *__stdcall GetCurrentProcess();
extern "C" __declspec(dllimport) int __stdcall SetPriorityClass(void *processo, unsigned long classe);
// sor: Windows 11 slows down the timers of a program whose window is hidden, covered or silent: the 1 ms clock
// raylib asks for is then ignored, the game's clock wakes up to 15 ms late and pictures come late (small pauses).
// The game asks not to be slowed down (ProcessPowerThrottling: full speed, its timer resolution always honoured).
extern "C" __declspec(dllimport) int __stdcall SetProcessInformation(void *processo, int classe, void *dati, unsigned long misura);
// sor: the disc this program was built for (SOR_DISC_SERIAL, pc/sor_indirizzi.h), handed to sor-gs.dll for its textures.
extern "C" __declspec(dllimport) int __stdcall SetEnvironmentVariableA(const char *nome, const char *valore);
#include "sor_indirizzi.h"

#include <atomic>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <io.h>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <unordered_map>
void sorGpuMirrorClose(); // ps2xRuntime gs_pcsx2_mirror.cpp
void sorSetRuntimePoolBase(uint32_t base); // ps2xRuntime Kernel/Syscalls/RPC.cpp

void sorInstallaSostituzioni(PS2Runtime &rt); // sor_hle.cpp
bool sorCartaChiara();                          // sor_fogli.cpp (a texture pack's light paper under the talks)
void sorFogliAllAvvio(const std::string &disc);  // sor_fogli.cpp (our words on the pictures of the player's disc)
void sorOimInstalla(PS2Runtime &rt);           // sor_oim.cpp (the European disc's pictures from mods\oim)
float sorLetterStep(int code); // sor_mods.cpp: how far a letter of his 10x20 font moves the pen, 0 = not his font
bool sorLettersOwn(int boxW, int boxH); // sor_mods.cpp: a font of his (letters/<font>/widths.txt)
void sorTrucchiInstalla(PS2Runtime &rt);       // sor_trucchi.cpp (debug cheats, only with SOR_CHEATS)
void sorSalvaRapidoInstalla(PS2Runtime &rt);   // sor_salvarapido.cpp (debug quick save F5/F4, only with quicksave.on)
void sorAttoriInstalla(PS2Runtime &rt);        // sor_attori.cpp (debug actor list F10 -> attori.txt, only with SOR_ACTORS=1)
void sorCameraInstalla(PS2Runtime &rt);        // sor_camera.cpp (debug free camera, only with SOR_FREECAM=1)
void sorVignettaInstalla(PS2Runtime &rt);      // sor_vignetta.cpp (screen veil off, only with SOR_NO_VIGNETTE=1)
void sorFontOmbraInstalla(PS2Runtime &rt);     // sor_vignetta.cpp (HD menu letters: the game's outline copies off)
void sorMouseInstalla(PS2Runtime &rt);         // sor_mouse.cpp (mouse look, SOR_MOUSE_LOOK=1 from the launcher)
void sorTextureTagInstalla(PS2Runtime &rt);    // sor_texturetag.cpp (who draws each texture, only with SAVE TEXTURES)
void sorStampaTraccia();                       // sor_hle.cpp (con SOR_TRACCIA)
void sorProfiloAvvia();                        // sor_profilo.cpp (con SOR_PROFILO)
void sorSettingsEarly();                       // sor_settings.cpp: saved VU1 ENGINE and TIMINGS, before the engine starts
void sorProfiloScrivi();
void sorAlzaPrioritaThread();                   // sor_prove.cpp
extern "C" void sorFastControllers(void);      // sor_joystick.c: no 40 seconds of wait for a keyboard that does not answer
void sorProveAvvia(PS2Runtime *rt);             // sor_prove.cpp (SOR_TEMPI, SOR_TELECOMANDO)
void sorGsRapporto();                          // gs_frontend.cpp (conteggi dei disegni)
void sorVu1Installa(PS2Memory &memoria);        // sor_vu1.cpp (SOR_VU1: PCSX2's microVU, or both VU1s compared)
void sorBlackboxStart();                       // sor_blackbox.cpp
void sorBlackboxSetRuntime(PS2Runtime *rt);
void sorBlackboxInstall(PS2Runtime &rt);
void sorBlackboxFatal(const char *reason, const char *message);
bool sorBlackboxClosedByUser();
bool sorSchermataInizialeAccesa();              // sor_inizio.cpp: the start screen's switch (start-screen.on)
bool sorSchermataIniziale();                    // sor_inizio.cpp: the start screen; false = window closed on it
void sorDiscoDiretto();                         // sor_disco.cpp: started with no arguments
const char *sorDiscoElf();                      // sor_disco.cpp: the game file of the disc chosen at START
const char *sorDiscoIso();                      // sor_disco.cpp: the disc image chosen at START
std::string sorDiscoCarteInstallato();          // sor_disco.cpp: the memory cards when the European disc is installed

// Widescreen 16:9 (SOR_WIDESCREEN=1, from the launcher): read by the translated camera code
// (pc/widescreen_gen.py), by the window size and by sor-gs.dll.
// The shape as a number (0 4:3, 1 16:9, 2 21:9, 3 32:9), read at the first question and again at the start screen's
// START (sorWideReread: its SETTINGS page sets SOR_WIDESCREEN after the window opened).
static int g_sorWide = -1;
static int sorWideRead()
{
    const char *e = std::getenv("SOR_WIDESCREEN");
    return e && e[0] >= '1' && e[0] <= '3' ? e[0] - '0' : 0;
}
void sorWideReread() { g_sorWide = sorWideRead(); }

bool sorWidescreenOn()
{
    if (g_sorWide < 0)
        g_sorWide = sorWideRead();
    return g_sorWide >= 1;
}

// Widescreen 21:9 (SOR_WIDESCREEN=2): the same constants, wider (pc/widescreen_gen.py).
bool sorUltrawideOn()
{
    return sorWidescreenOn() && g_sorWide >= 2;
}

// The gameplay camera's widened constants were just read (pc/widescreen_gen.py): counted, so that the GS shows
// the wide picture only while the game is played (gs_pcsx2_mirror.cpp, sorWideCameraRecent).
std::atomic<unsigned> g_sorWideCamera{0};
// draw_life_gauge (0x200D90) runs: the life bar is on screen, so it is the game even when a talk's camera is not the
// game's (21/11, the author: during a talk the life bar and the talk's parchment were stretched)
std::atomic<unsigned> g_sorLifeGauge{0};
bool sorWideCamera()
{
    g_sorWideCamera.fetch_add(1, std::memory_order_relaxed);
    return sorWidescreenOn();
}

// A view that stays 4:3 on a wide screen: the films (MPEG.cpp, classMOVIE_TASK), the pause menu and the title
// menus (pc/widescreen_gen.py) call this. The GS shows them 4:3 and the rest wide (gs_pcsx2_mirror.cpp).
std::atomic<unsigned> g_sorFourThree{0};
// Films only (MPEG.cpp): since 9/11 (the author) only the films stay 4:3; menus and the game's scenes are shown
// wide (stretched). SOR_WIDE_AUTO=1 brings back the old automatic 4:3 for menus and scenes.
std::atomic<unsigned> g_sorFilmFourThree{0};
void sorFilmFourThree()
{
    g_sorFilmFourThree.fetch_add(1, std::memory_order_relaxed);
}
void sorFourThree()
{
    g_sorFourThree.fetch_add(1, std::memory_order_relaxed);
}

// The camera makes a view (classCAMERA::make_view_mat and make_view_matF, pc/widescreen_gen.py): with no
// sorWideCamera() in it for a quarter of a second, it is one of the game's own scenes, shown 4:3.
std::atomic<unsigned> g_sorCameraAny{0};
void sorCameraView()
{
    g_sorCameraAny.fetch_add(1, std::memory_order_relaxed);
}

// FIELD OF VIEW (SOR_FOV=<percent>, from the launcher's GRAPHICS > FIELD OF VIEW; the author, 10/11/2026): the
// gameplay camera's view that much wider (100 = as on the PS2, at most 150). Used by the translated code
// (pc/widescreen_gen.py): the camera's screen distance in classCAMERA::make_view_mat (camera+0x3C, which makes both
// the view and the clip matrices, so the edges are clipped for the wider view) and the area's screen distance in
// classAREA::area_init (224 / tan) are multiplied by this (100 / percent). make_view_matF, used by the game's own
// scenes, keeps the original view, as the widescreen does.
float sorFovScale()
{
    static const float k = []
    {
        const char *e = std::getenv("SOR_FOV");
        const int p = e ? std::atoi(e) : 100;
        return p > 100 && p <= 150 ? 100.0f / static_cast<float>(p) : 1.0f;
    }();
    return k;
}

// Widescreen 32:9 (SOR_WIDESCREEN=3), for super-wide monitors.
bool sorSuperwideOn()
{
    return sorWidescreenOn() && g_sorWide == 3;
}

// HUD not stretched on a wide screen (the author, 20/11/2026: «leghiamo le immagini dell'HUD al bordo dello schermo...
// quelli che stanno al centro non vanno toccati, vanno solo resi non più stretchati»). The game draws its 4:3 picture
// and the GS widens all of it, so the 2D pictures (life bar, frames, buttons) come out k times too wide. Every 2D
// picture goes through Spr_trans_sub (0x335b90), called only by classANM_SPR::spr_gp_disp (0x334c00); each call of
// spr_gp_disp goes through sorHudCall (pc/widescreen_gen.py), which says from where it was called (the "site").
// Everywhere (the game, its menus and its scenes; since 20/11, the author: «deve essere proprio tutto fluido»), sorHudSqueeze makes
// each picture k times narrower and moves it towards its anchor: the left edge, the right edge or the centre, chosen
// from where the site's pictures were in the last frame (left third, right third, middle). Pictures drawn on things in
// the game (the lock-on cursor, signs over people: SOR_HUD_KEEP sites) and pictures as wide as the screen stay as
// they are. SOR_HUD_STRETCH=1 brings the old stretched HUD back.
static unsigned g_sorHudFrame = 0;
static unsigned g_savePaperFrame = ~0u - 3u;
static unsigned g_briefingPaperFrame = ~0u - 3u; // the page before a match (Briefing task, its memo): paper too (30/12/2026)
static std::atomic<unsigned> g_sorMenuPage{0x80000000u}, g_sorMapPage{0x80000000u}, g_sorFrameNow{0};
void sorHudFrame() { g_sorHudFrame++; g_sorFrameNow.store(g_sorHudFrame, std::memory_order_relaxed); }   // classSYSTEM::wbuf_swap, once a frame (pc/widescreen_gen.py)
// pc/sor_tasti.cpp: one of the game's full menu pages (kMenus43) was drawn in the last frames: there Q and E turn the pages.
// The map opened while playing is not a page to turn: its legend opens with square, so there the keys stay the player's own.
bool sorMapPageOn() { return g_sorFrameNow.load(std::memory_order_relaxed) - g_sorMapPage.load(std::memory_order_relaxed) <= 3u; }
bool sorMenuPageOn() { return g_sorFrameNow.load(std::memory_order_relaxed) - g_sorMenuPage.load(std::memory_order_relaxed) <= 3u; }
// TALK, PICK UP, the weapons' names (classITEM_DISP::entry_arrow_icon 0x204DC0): a button, a word, a bar and a thin line hung on
// a point of the 3D world. They were left alone (site 1) and came out stretched. The whole group is made narrower about that
// point (sp+0xB0 of the function, 1/16 pixel from 0x7000), so its pieces stay together (26/12/2026).
static uint32_t g_iconFrame = 0;   // the function's stack while it runs
static const uint8_t *g_iconRam = nullptr;
static PS2Runtime::RecompiledFunction g_iconDraw = nullptr;
static uint32_t g_barPiece = 0; // the piece changed by sorItemBar while the function runs
static float sorWideK() { return sorSuperwideOn() ? 8.0f / 3.0f : sorUltrawideOn() ? 16.0f / 9.0f : 4.0f / 3.0f; }
static void iconDraw(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
{
    const uint32_t old = g_iconFrame;
    static uint32_t back = 0; // where the function returns: before that it can stop half way and go on later
    if (ctx->pc == SA(0x204DC0u))
        back = GPR_U32(ctx, 31);
    if (ctx->pc == SA(0x204DC0u))
        g_iconFrame = GPR_U32(ctx, 29) - 0xE0u, g_iconRam = rdram;
    g_iconDraw(rdram, ctx, rt);
    g_iconFrame = old;
    if (g_barPiece && ctx->pc == back) // finished: the coloured piece as it was (sorItemBar)
    {
        rdram[g_barPiece] = uint8_t(rdram[g_barPiece] - 2);
        *(uint16_t *)(rdram + g_barPiece + 8) = 8;
        g_barPiece = 0;
    }
}
// The wear of a weapon on the ground (29/12/2026, the author's pictures): the colour is a piece of 8 pixels with an empty one at
// each side, stretched by wear / 8 (wear 0..40) from the frame's outer edge. Full it fills the frame's window (5..35), but the
// empty side shrinks with it: a worn weapon showed a little square on the frame's end. Now it starts at the window's edge and
// only its solid middle (4 pixels) is stretched, so the ends are sharp too: 30 pixels when full, as before.
// Called where the game works out the piece's place (what 0) and its stretch (what 1).
uint32_t sorItemBar(uint8_t *rdram, uint32_t v, uint32_t wear, int what)
{
    if (what == 1)
        return g_barPiece ? wear * 48u : v;
    const uint32_t list = *(const uint32_t *)(rdram + ((SA(0x4FFB00u) + 0x24u + 0xDu * 4u) & PS2_RAM_MASK)) & PS2_RAM_MASK;
    if (g_barPiece || !list || wear > 40u || *(const uint32_t *)(rdram + list) != 1u)
        return v;
    const uint32_t e = list + 4u;
    if (*(const uint16_t *)(rdram + e + 8) != 8u || rdram[e + 2] || rdram[e] > 250u)
        return v;
    rdram[e] = uint8_t(rdram[e] + 2);
    *(uint16_t *)(rdram + e + 8) = 4;
    g_barPiece = e;
    return v + 5u * 16u;
}
uint32_t sorIconLine(uint8_t *rdram, uint32_t x)   // the far end of the thin line (pc/widescreen_gen.py)
{
    if (!g_iconFrame || !sorWidescreenOn())
        return x;
    const int32_t a = (int32_t)(*(const uint32_t *)(rdram + ((g_iconFrame + 0xB0u) & PS2_RAM_MASK)));
    return (uint32_t)(a + (int32_t)((float)((int32_t)x - a) / sorWideK()));
}
static uint32_t g_sorHudSite = 0;   // 0: no site, 1: a picture drawn on the 3D world; both not touched
uint32_t sorHudSiteSwap(uint32_t site)
{
    uint32_t old = g_sorHudSite;
    g_sorHudSite = site;
    return old;
}
// every call of classANM_SPR::spr_gp_disp (pc/widescreen_gen.py): the outermost caller is the site; keep: 1, not touched
bool sorHudCall(bool keep, uint32_t group, PS2Runtime *r, uint8_t *m, R5900Context *c, uint32_t t, uint32_t s, uint32_t f,
                PS2Runtime::GuestBranchKind k, const char *n)
{
    const uint32_t o = g_sorHudSite;
    g_sorHudSite = o ? o : keep ? 1u : group ? group : s;
    const bool ok = r->dispatchGuestBranch(m, c, t, s, f, k, n);
    g_sorHudSite = o;
    return ok;
}
// a bar the life gauge draws by itself (classPRIM_OT_entry, pc/widescreen_gen.py): squeezed as one group with the
// gauge's pictures (the site is the gauge function's start)
// SOR_HUD_LOG=1: every kind of record the game adds to its draw list while playing, once, with who adds it
// (classPRIM_OT_entry, pc/widescreen_gen.py) and its first words, in sor_hud.log: to find what draws the HUD
static bool sorHudGameplay();
void sorHudLog(uint32_t ra, uint32_t w1, uint32_t w8, uint32_t w10)
{
    static const bool on = [] { const char *e = std::getenv("SOR_HUD_LOG"); return e && e[0] == '1'; }();
    if (!on)
        return;
    static std::unordered_map<uint64_t, int> seen;
    const uint64_t key = ((uint64_t)ra << 32) | (w1 & 0xFFFFu);
    if (seen[key]++)
        return;
    static FILE *f = std::fopen("sor_hud.log", "w");
    if (f) { std::fprintf(f, "ra=%08x type=%08x w20=%08x w28=%08x\n", ra, w1, w8, w10); std::fflush(f); }
}
bool sorHudSqueeze(int32_t *x);
bool sorHudSqueezeAt(uint32_t site, int32_t *x);
// The language screen on a wide screen (the author, 20/11/2026: «mantenere il 21 noni, lasciare la scelta delle
// bandiere in 4/3... l'immagine dietro la puoi diminuire... nei bordi... una specie di sfocatura verso il nero»).
// While classPALSELECT_TASK::trans_main (0x329B90) runs, sorHudSqueeze puts every 2D picture and letter 4:3 in the
// middle, the background too; the background is first drawn once more as wide as the screen and dark (its colour,
// Spr_trans_sub's stack word 0x70, times 0.3), so the sides show a dim hint of it instead of black.
static unsigned g_sorPalFrame = 0x80000000u;
static bool g_sorPalBackdrop = false;
static bool g_jumpMap = false, g_inlineButton = false;
static unsigned choiceFrame = ~0u;
// The shop (classSHOP::trans 0x30AC00): its line of buttons is one centred text, but the circle lies just past two thirds
// of the screen and was taken for START / SKIP, which stay in the right corner (30/12/2026, the author's picture).
static unsigned g_shopFrame = 0x80000000u;
// Num_print (0x213190) writes each digit alone, one cell (1.2 x size) apart, at the cell's left: the 1 and the 5 of the
// modern letters are narrower and left a hole after them. They are put in the middle of the cell (30/12/2026).
static PS2Runtime::RecompiledFunction g_messPrint = nullptr;
static void messPrint(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
{
    if (ctx->pc == SA(0x2183D0u) && GPR_U32(ctx, 31) == SA(0x213190u) + 0x204u)
    {
        const uint32_t digit = (GPR_U32(ctx, 5) & 0xFFFFu) - 0x280u, size = GPR_U32(ctx, 9) & 0xFu;
        const int32_t more = digit == 1u ? int32_t(size * 27u + 50u) / 100 : digit == 5u ? int32_t(size * 9u + 50u) / 100 : 0;
        if (more && sorLettersOwn(10, 20)) // the game's own digits fill their cell
            SET_GPR_S32(ctx, 7, (int32_t)GPR_U32(ctx, 7) + more);
    }
    g_messPrint(rdram, ctx, rt);
}
static PS2Runtime::RecompiledFunction g_shopTrans = nullptr;
static void shopTrans(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
{
    const uint32_t shop = GPR_U32(ctx, 4) & PS2_RAM_MASK;
    if (ctx->pc == SA(0x30AC00u) && (rdram[shop + 0x52u] & 1u)) // the list is on screen
        g_shopFrame = g_sorHudFrame;
    g_shopTrans(rdram, ctx, rt);
}
static void wideEvent(const char *page, const char *result)
{
    static std::unordered_map<const char *, unsigned> seen;
    auto it = seen.find(page);
    if (it == seen.end() || g_sorHudFrame - it->second > 3u)
        std::printf("[sor] wide menu: %s: %s\n", page, result);
    seen[page] = g_sorHudFrame;
}
static bool sorPalselectOn() { return g_sorHudFrame - g_sorPalFrame <= 2u; }
static unsigned g_sorStoryFrame = 0x80000000u;   // the story parchment (classSTORY_TASK) on screen: set in menu43
static bool sorStoryOn() { return g_sorHudFrame - g_sorStoryFrame <= 2u; }
bool sorStory43() { return sorStoryOn() && sorWidescreenOn(); }   // its records of kind 0x14 too (widescreen_gen.py)
bool sorGpuDrawsWindow();
bool sorGpuWideWindow();
static bool g_briefingMap = false, g_menuPicture = false;
static bool g_dllLetter = false; // only during the original PRIM_OT_entry call
static bool g_boxLetter = false;
static bool backTrace()
{
    static const bool on = [] { const char *e = std::getenv("SOR_BACK_LOG"); return e && *e == '1'; }();
    return on;
}
bool sorBriefing43() { return g_briefingMap; } // only inside map_entry, not the next two frames
// System::packet_malloc checks this cursor against the following end pointer.
static constexpr uint32_t kPacketCursor = SA(0x4ECD3Cu);
// The PS2 kernel's memory, which the game does not use: the first 64 KB of the callbacks' stacks region (main), for pageSides.
static constexpr uint32_t kSidesMemory = 0x00080000u, kSidesMemoryEnd = 0x00090000u;
// Four layers, each eight disc strips and four strokes. Reuse four records; keep three frames.
static constexpr uint32_t kMarkerBlock = (4u * (8u + 4u) - 4u) * 48u;
static constexpr uint32_t kMarkerBase = kSidesMemoryEnd - 3u * kMarkerBlock;
static int markerCount = -1;
static uint32_t markerRecords[4], markerTable, markerSlot;
enum WidePicture { TitleArt = 1, SecretsArt = 2, BriefingArt = 4, SubMenuArt = 8 };
static bool hasWidePicture(WidePicture page)
{
    if (!sorGpuDrawsWindow())
        return false;
    // The shipped flat PNG packs (mods/review/wide_background.py), once after START.
    static const int pictures = [] {
        if (const char *mods = std::getenv("SORGS_MODS"); mods && *mods == '0')
            return 0;
        const char *serial = std::getenv("SORGS_SERIAL"), *lang = std::getenv("SORGS_LANG");
        const bool ru = lang && std::string(lang) == "ru";
        const auto dir = std::filesystem::u8path(GetApplicationDirectory()) / "textures" /
            (serial && *serial ? serial : SOR_DISC_SERIAL) / "replacements" /
            (sorSuperwideOn() ? "0-wide-32x9" : sorUltrawideOn() ? "0-wide-21x9" : "0-wide-16x9");
        std::error_code ec;
        auto file = [&](const char *name) { return std::filesystem::is_regular_file(dir / name, ec); };
        return (file("c8f652bcad83b807-9f073c70462c1ba6-r0x448-00002653.png") ? TitleArt : 0) |
               (file(ru ? "dd0ce1d72601d5c-2cc7e99982450114-r513x513-00002653.png" :
                          "3016ccbefb8ff400-2cc7e99982450114-r513x513-00002653.png") ? SecretsArt : 0) |
               (file("22fa81d1f7f77b6-d28ca6432b1301db-00002653.png") ? BriefingArt : 0) |
               (!std::filesystem::is_empty(dir, ec) && !ec ? SubMenuArt : 0); // the pack as a whole
    }();
    return (pictures & page) != 0;
}
// sor-tuning.ini beside the game (26/11/2026, the author: «se mi spiegassi come si fa, che lo posso fare manualmente io e
// lo vedo visivamente in gioco»): numbers he changes himself, read again within a second of being saved.
// story_sides: 0 black, 1 haze (from the picture's edge), 2 picture (the 0-wide packs, mods/review/story_sides.py);
// story_buttons_x, story_next_x: the story page's X / O buttons and its "/ NEXT", in page pixels.
#include <filesystem>
#include <string>
struct SorTuning { int storySides = 1, storyButtonsX = 0, storyNextX = 0; };
static const SorTuning &sorTuning()
{
    static SorTuning t;
    static std::filesystem::file_time_type seen{};
    static auto lastCheck = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    if (now - lastCheck < std::chrono::milliseconds(500))
        return t;
    lastCheck = now;
    std::error_code ec;
    const auto when = std::filesystem::last_write_time("sor-tuning.ini", ec);
    if (ec || when == seen)
        return t;
    seen = when;
    SorTuning n;
    if (FILE *f = std::fopen("sor-tuning.ini", "r"))
    {
        char line[256], key[64], val[64];
        while (std::fgets(line, sizeof line, f))
        {
            if (std::sscanf(line, " %63[a-z_0-9] = %63s", key, val) != 2)
                continue;
            const std::string k = key, v = val;
            if (k == "story_sides")
                n.storySides = v == "black" ? 0 : v == "haze" ? 1 : v == "picture" ? 2 : std::atoi(val);
            else if (k == "story_buttons_x")
                n.storyButtonsX = std::atoi(val);
            else if (k == "story_next_x")
                n.storyNextX = std::atoi(val);
        }
        std::fclose(f);
    }
    t = n;
    std::printf("[sor] sor-tuning.ini: story_sides %d, story_buttons_x %d, story_next_x %d\n", t.storySides,
                t.storyButtonsX, t.storyNextX);
    std::fflush(stdout);
    return t;
}
bool sorMenu43() { return sorPalselectOn() && sorWidescreenOn(); }   // the menus made 4:3 (pc/widescreen_gen.py)
namespace
{
    PS2Runtime::RecompiledFunction g_palTrans = nullptr, g_sprTrans = nullptr;
    // The title screen and its menu (classTITLE_TASK::title_trans 0x13DA70; 20/11/2026, the author: «lo sfondo che si
    // deve fare sempre in quattro terzi... le scritte del menu... tutti i quadrati... sempre in quattro terzi») are
    // made 4:3 in the middle the same way.
    // Then the sub-menus too (20/11, the author: «i sottomenu... sono schiacciati, anche quelli vanno sistemati»):
    // options (classCONFIG::trans 0x2FB170), load/save (classSAVELOAD::disp 0x33CE40), the move list
    // (classSALVO_LIST::trans 0x3EC7A0), extras (classOMAKE_TASK::trans_game 0x3F8960, trans_cheat 0x3F9440,
    // trans_top 0x3FB290). Their records in the draw list are squeezed as well (pc/widescreen_gen.py, sorMenu43).
    const uint32_t kMenus43[] = {SA(0x13DA70u), SA(0x2FB170u), SA(0x33CE40u), SA(0x3EC7A0u), SA(0x3F8960u),
                                 SA(0x3F9440u), SA(0x3FB290u), SA(0x3FA0B0u), SA(0x3F9D30u),    // + art gallery (trans_art), its pictures (trans_pic)
                                 SA(0x13D940u),
                                 // + the briefing page before a match (classBRIEFING_MEMO::trans, arena_memo_trans,
                                 // mission_memo_trans; 21/11, the author: «mostra l'arena... tutta roba strecciata»)
                                 SA(0x350A20u), SA(0x3503F0u), SA(0x350780u),
                                 // its task (the title, the lines, the talk at the bottom): main_loop, move_main
                                 SA(0x336860u), SA(0x336590u),
                                 // + the story parchment before a chapter (classSTORY_TASK: Story_task_main, move_main;
                                 // 25/11, the author: «la pagina di spiegazione prima di iniziare... è strecciata», and
                                 // the X button drawn over NEXT): the whole page 4:3, even its pieces as wide as the
                                 // screen, their edges smeared on the black sides (sorStoryOn, sprTrans)
                                 SA(0x348BD0u), SA(0x348360u),
                                 // + the chapter's title page («CHAPTER 1: THE WICKEDNESS OF MEN» and the quote under it;
                                 // classSUBTITLE_TASK: Subtitle_task_main, main_loop, move_main; 26/11, the author: «sono
                                 // strecciate e vanno messe in quattro terzi... lo sfondo ai lati... nero»)
                                 SA(0x3641E0u), SA(0x363FC0u), SA(0x363E80u),
                                 // + the pause menu (START) and its pages: classPAUSE_MENU::trans, menu_trans,
                                 // classSTATUS::trans, classMAP::trans, classBIOGRAPHY::trans (21/11, the author)
                                 SA(0x349270u), SA(0x349000u), SA(0x2FDF00u), SA(0x2FC500u), SA(0x3E3660u),
                                 // Destination map, battle selection, results (including the save question).
                                 SA(0x30D740u), SA(0x3F57C0u), SA(0x3DD0E0u), SA(0x3DB180u), SA(0x3DBAE0u),
                                 // Game Over (classGAMEOVER_TASK::move_main, move_direct; 27/12: stretched at 21:9).
                                 SA(0x2F6210u), SA(0x2F5F30u)};
    const char *const menuNames[] = {"Title", "Options", "Load/save", "Salvos", "Mini games", "Cheats", "Extras",
        "Art gallery", "Gallery picture", "Capcom", "Briefing", "Arena", "Mission", "Briefing task", "Briefing text",
        "Story", "Story text", "Chapter", "Chapter title", "Chapter text", "Pause", "Pause list", "Status", "Map",
        "Biography", "Rome map", "Battle select", "Results", "Result panel", "Result save", "Game over", "Game over (direct)"};
    static_assert(sizeof(menuNames)/sizeof(*menuNames) == sizeof(kMenus43)/sizeof(*kMenus43));
    static const char *lastMenu = "none";
    static uint32_t lastTask = 0;
    static unsigned lastMenuFrame = 0x80000000u;
    PS2Runtime::RecompiledFunction originalButton = nullptr;
    // queue_move checks these fields immediately after disp (217FC0..217FD4).
    bool hasMessageBox(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime, uint32_t msg)
    {
        return (int16_t)READ16(ADD32(msg, 0x4F12)) > 0 && (READ8(ADD32(msg, 0x4F02)) & 4u);
    }
    bool boxButton = false;
    void inlineButton(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        // First button_disp call in MESSAGE::disp uses the text pen. The other
        // call is a stand-alone prompt and must keep its screen anchor.
        const bool previous = g_inlineButton;
        g_inlineButton = GPR_U32(ctx, 31) == SA(0x215AB4u) + 8u;
        const bool oldBox = boxButton;
        boxButton = g_inlineButton && sorWidescreenOn() && !sorPalselectOn() &&
                    hasMessageBox(rdram, ctx, rt, GPR_U32(ctx, 4));
        originalButton(rdram, ctx, rt);
        boxButton = oldBox;
        g_inlineButton = previous;
    }
    PS2Runtime::RecompiledFunction g_menus43[sizeof(kMenus43) / sizeof(kMenus43[0])] = {};
    const uint32_t kPalTrans = SA(0x329B90u);   // the American disc runs it too: its start (the memory card check, 21/11)
    const uint32_t kSprTrans = SA(0x335B90u);
    // the life bar's functions: draw_life_gauge, classGAUGE::entry00_life_gauge, classGAUGE::move00_normal_gauge
    const uint32_t kLifeGauge[] = {SA(0x200D90u), SA(0x20F400u), SA(0x211B60u)};
    PS2Runtime::RecompiledFunction g_lifeGauge[3] = {};
    void lifeGauge(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        for (int i = 0; i < 3; i++)
            if (ctx->pc == kLifeGauge[i] && g_lifeGauge[i])
            {
                if (i != 2)   // move00_normal_gauge runs also when the bar is not shown (the films): not counted
                    g_sorLifeGauge.fetch_add(1, std::memory_order_relaxed);
                g_lifeGauge[i](rdram, ctx, rt);
                return;
            }
    }
    void palTrans(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        if (ctx->pc == kPalTrans)
            g_sorPalFrame = g_sorHudFrame;
        g_palTrans(rdram, ctx, rt);
    }
    uint32_t g_inMenu = 0; // the kMenus43 function running now
    // The parchment pages (options, salvos, stats, memo, profiles) on a wide screen: their 4:3 picture ended in a hard
    // black edge. Plain bands of the page's own dark border colour go out to black on both sides and over the picture's
    // outermost pixels: no texture, so no dirty stripes (24/12, the author: «con le sfumature adattate»).
    PS2Runtime::RecompiledFunction g_primEntry = nullptr;

    // classANM_SPR::spr_gp_disp takes the number of pictures to draw from the area's data and writes them with no check of
    // the room left. When the area goes away with a group still on screen, that number is garbage: the loop filled the
    // memory up to the stacks and the game stopped (1/1/2027, American disc, hidden run: area 036 to 066). No group of
    // the game comes near kMostPictures; a group that says more is not drawn.
    PS2Runtime::RecompiledFunction g_spriteGroup = nullptr;
    constexpr uint32_t kMostPictures = 1024u;
    void spriteGroup(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        PS2Runtime *runtime = rt;
        const uint32_t sheet = GPR_U32(ctx, 4), index = GPR_U32(ctx, 5);
        if (sheet >= 0x100000u && sheet < 0x1FFF000u && index < 0x136u)
        {
            const uint32_t group = READ32(ADD32(sheet, 0x24u + index * 4u));
            const bool inside = group >= 0x100000u && group < 0x1FFFFF0u && !(group & 3u);
            const uint32_t count = group && inside ? READ32(group) : 0u;
            if (group && (!inside || ((int32_t)count > 0 && count > kMostPictures)))
            {
                static int told = 0;
                if (told++ < 20)
                    std::printf("[sor] picture group %x not drawn: data at %x says %u pictures\n", index, group, count);
                SET_GPR_U32(ctx, 2, 0u);
                ctx->pc = GPR_U32(ctx, 31);
                return;
            }
        }
        g_spriteGroup(rdram, ctx, rt);
    }
    bool g_pageEdge = false;         // one of these pages drew something in this call (primEntry)
    bool g_letterLow = false;        // the letter being printed is left to sor-gs.dll (primEntry)
    uint32_t g_letterTable = 0;      // the drawing list the letters go in (primEntry)
    // The pages made of one picture (title, main menu, SECRETS OF ROME, ART GALLERY, mini games, cheats, load / save):
    // where that picture went, for the same sides (26/12, the author, on the photo of SALVOS: «questa sfumatura devono averla tutte»).
    uint32_t g_picTable = 0, g_picSlot = 0;
    bool g_picWatch = false;         // primEntry notes the picture's list and slot
    int g_picInset = 0;              // != 0: a picture was drawn, its outer pixels to cover
    bool g_alertSides = false;       // the violence notice's sides (primEntry)
    // Only SALVOS keeps pageSides; OPTIONS, pause menu (MEMO, STATS, BIOGRAPHY) and MAP have no side fade.
    bool sidePage(uint32_t f)
    {
        return f == SA(0x3EC7A0u);
    }
    void pageSides(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt, uint32_t table, uint32_t slot, int inset)
    {
        PS2Runtime *runtime = rt;
        constexpr int F = 10, W = 512 * 16;
        constexpr uint32_t size = 0x20u;
        // many thin bands, each colour's rounding carried to the next one: no visible stripes (26/12)
        constexpr int N = 144; // leave room for the antialiased marker
        if (!g_primEntry || !table)
            return;
        // Their records live in memory of ours, never in the game's drawing buffer: the page's function can come back
        // half-way (another thread's turn) with the buffer's cursor still in a register, to be stored later. Records
        // taken from that cursor here were then written over by the game's next ones: broken list, the game stopped
        // (26/12/2026, the author, SALVOS). Six blocks in turn: a list is drawn within two pictures.
        constexpr uint32_t block = 2u * (N + F) * size;
        static_assert(6u * block <= kMarkerBase - kSidesMemory);
        static uint32_t turn = 0;
        const uint32_t next = kSidesMemory + block * (turn++ % 6u);
        const float k = sorSuperwideOn() ? 8.0f / 3.0f : sorUltrawideOn() ? 16.0f / 9.0f : 4.0f / 3.0f;
        const int L = W / 2 - (int)((float)(W / 2) / k), in = (int)(inset * 16 / k);
        const bool black = g_inMenu == SA(0x2F6210u) || g_alertSides;   // Game Over and the violence notice are dark pictures: black sides, a longer fade, no parchment brown
        int soft = (int)(22 * 16 / k);
        const R5900Context before = *ctx;
        const bool oldBackdrop = g_sorPalBackdrop;
        g_sorPalBackdrop = true;   // already in screen units: not squeezed again
        uint32_t rec = next;
        float carry[3] = {};
        auto rect = [&](int side, int a, int b, float gain, uint32_t alpha) {   // a, b: from the screen's side inwards
            const int xa = side ? W - b : a, xb = side ? W - a : b;
            auto c = [&](int i, float v) {
                const float want = (black ? 0.0f : v) * gain + carry[i];
                const int out = std::max(0, (int)std::lround(want));
                carry[i] = want - (float)out;
                return (uint32_t)out;
            };
            const uint32_t red = c(0, 34), green = c(1, 27), blue = c(2, 22);
            WRITE32(rec, 0x80000000u);
            WRITE32(rec + 4u, 0x14180246u | 0x32000u);
            WRITE32(rec + 8u, 0x80000000u | (blue << 16) | (green << 8) | red);
            WRITE32(rec + 12u, alpha << 24);   // the blend's fixed opacity
            WRITE32(rec + 16u, (0x7900u << 16) | (uint32_t)(0x7000 + xa));
            WRITE32(rec + 20u, 0x00FFFFFCu);
            WRITE32(rec + 24u, ((0x7900u + 224u * 16u) << 16) | (uint32_t)(0x7000 + xb));
            WRITE32(rec + 28u, 0x00FFFFFCu);
            *ctx = before;
            SET_GPR_U32(ctx, 4, table);
            SET_GPR_U32(ctx, 5, rec);
            SET_GPR_U32(ctx, 6, slot);
            ctx->pc = SA(0x1378E0u);
            g_primEntry(rdram, ctx, rt);
            rec += size;
        };
        for (int side = 0; side < 2; side++)
        {
            carry[0] = carry[1] = carry[2] = 0.0f;
            if (black)
                soft = (int)((g_alertSides ? 60 : side ? 12 : 70) * 16 / k);   // right: short, CONTINUE and QUIT end 26 pixels from the edge
            for (int j = 0; j < N; j++)
            {
                const float t = (j + 1.0f) / N;
                rect(side, (L + in) * j / N, (L + in) * (j + 1) / N, t * t * (3.0f - 2.0f * t), 0x80u);
            }
            for (int j = 0; j < F; j++)
            {
                const float t = 1.0f - (j + 0.5f) / F;
                rect(side, L + in + soft * j / F, L + in + soft * (j + 1) / F, 1.0f, (uint32_t)std::lround(128.0f * t * t * (3.0f - 2.0f * t)));
            }
        }
        *ctx = before;
        g_sorPalBackdrop = oldBackdrop;
    }
    // The sides of a page that is one picture. Inside a slot the last record goes on screen first, so they take the slot
    // after the picture's (slots go on screen from 0 up; one before, the sides' depth hid the picture's edge).
    void pictureSides(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt, int inset)
    {
        static uint32_t told = 0;
        if (told != g_inMenu)
        {
            told = g_inMenu;
            std::printf("[sor] page sides: picture of %06x in slot %u\n", g_inMenu, g_picSlot);
            std::fflush(stdout);
        }
        if (g_picTable)
            pageSides(rdram, ctx, rt, g_picTable, g_picSlot + 1, inset);
    }
    void menu43(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        g_sorMenuPage.store(g_sorHudFrame, std::memory_order_relaxed);
        if (ctx->pc == SA(0x2FC500u))   // classMAP::trans
            g_sorMapPage.store(g_sorHudFrame, std::memory_order_relaxed);

        for (size_t i = 0; i < sizeof(kMenus43) / sizeof(kMenus43[0]); i++)
            if (ctx->pc == kMenus43[i] && g_menus43[i])
            {
                // the CAPCOM logo's function keeps running under the first film: there its SKIP went 4:3 too and
                // showed twice (21/11, the author: «il tasto start skip nei filmati appare due volte»)
                static unsigned lastFilm = 0;
                const unsigned film = g_sorFilmFourThree.load(std::memory_order_relaxed);
                const bool filmOn = film != lastFilm;
                lastFilm = film;
                if (!(kMenus43[i] == SA(0x13D940u) && filmOn))
                    g_sorPalFrame = g_sorHudFrame;
                if (kMenus43[i] == SA(0x348BD0u) || kMenus43[i] == SA(0x348360u))
                    g_sorStoryFrame = g_sorHudFrame;
                if (kMenus43[i] == SA(0x33CE40u)) g_savePaperFrame = g_sorHudFrame;
                if (kMenus43[i] == SA(0x336860u) || kMenus43[i] == SA(0x336590u)) g_briefingPaperFrame = g_sorHudFrame;
                const bool oldMap = g_jumpMap;
                const uint32_t oldMenu = g_inMenu;
                g_inMenu = kMenus43[i];
                if (sorWidescreenOn() && !filmOn)
                {
                    g_jumpMap |= kMenus43[i] == SA(0x30D740u);
                    wideEvent(menuNames[i], g_jumpMap ? "centred with markers" : "4:3 layout; background handled separately");
                }
                const bool oldEdge = g_pageEdge;
                g_pageEdge = false;
                // Diagnostic context only. Queued text may outlive its submitting task.
                if (backTrace())
                {
                    lastMenu = menuNames[i];
                    lastTask = kMenus43[i];
                    lastMenuFrame = g_sorHudFrame;
                }
                g_menus43[i](rdram, ctx, rt);
                const bool drawn = g_pageEdge && sidePage(kMenus43[i]);
                const bool inner = sidePage(oldMenu);   // a page inside another: the outer one draws the sides, once
                if (drawn && !inner && sorWidescreenOn() && !filmOn && (!sorGpuDrawsWindow() || sorGpuWideWindow()))
                    pageSides(rdram, ctx, rt, g_letterTable, 4, 11);
                g_pageEdge = oldEdge || (drawn && inner);
                g_jumpMap = oldMap;
                g_inMenu = oldMenu;
                return;
            }
    }
    // trans_pic's last spr_gp_disp, not its caption or trans_art's thumbnail grid.
    constexpr uint32_t gallerySite = SA(0x3F9D30u) + (0x3FA080u - 0x3F9D30u);
    // The options background is made of strips (classCONFIG::trans 0x2FB1E0), so it has no single picture to widen
    // like the title's. On a wide screen the strips on the 4:3 picture's left and right edges are drawn once more on
    // the black sides (20/11, the author: «i bordi tagliati netti con nero... bisogna fare la sfocatura»): only their
    // outermost background pixels. Filter them with two samples, increasingly
    // separated towards the outside. Spr_trans_sub's arguments: the corners' x in $a3, $t2, stack 8 and 32 (1/16 pixel,
    // 0..8192), u v w h at stack 56 64 72 80 (1/16 texel), mirrored when stack 88 < 0, the colour at stack 0x70.
    void sorSideFill(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime, const int32_t *x, int32_t lo, int32_t hi,
                     bool options = true, bool picture = false)
    {
        PS2Runtime *rt = runtime;
        const int32_t W = 512 * 16;
        if (hi - lo < 16 || (lo > 16 && hi < W - 16))
            return;
        const float k = sorSuperwideOn() ? 8.0f / 3.0f : sorUltrawideOn() ? 16.0f / 9.0f : 4.0f / 3.0f;
        // The gallery picture fades into white within its own outer ~32 pixels.
        // Cover that matte as well, without rescaling the remaining artwork.
        const bool gallery = picture && g_sorHudSite == gallerySite;
        // The map of Rome is a torn parchment: its own outer ~26 pixels are black, and black is all the old edge
        // filter could carry to the sides. The haze starts inside the parchment (24/12).
        const bool rome = picture && g_jumpMap;
        const int inset = gallery ? 36 : rome ? 30 : 0;
        const int32_t L = W / 2 - (int32_t)((float)(W / 2 - inset * 16) / k);
        if (L < 16)
            return;
        const uint32_t sp = GPR_U32(ctx, 29);
        const R5900Context before = *ctx;
        const uint32_t keep[5] = {READ32(ADD32(sp, 8)), READ32(ADD32(sp, 32)), READ32(ADD32(sp, 56)),
                                  READ32(ADD32(sp, 72)), READ32(ADD32(sp, 88))};
        const uint32_t colour = READ32(ADD32(sp, 0x70));
        const float u = (float)(keep[2] & 0xFFFFu), w = (float)(keep[3] & 0xFFFFu), span = (float)(hi - lo);
        const bool flip = ((int32_t)keep[4] < 0) != (x[0] > x[1]);   // the texel u is on the strip's right
        // how much of the picture is carried out: 30 pixels (the author, 20/11: «basta che si veda un minimo»), only 6
        // near the top, where the title OPTIONS touches the left edge
        const int32_t top = std::min(std::min((int32_t)GPR_U32(ctx, 8), (int32_t)GPR_U32(ctx, 11)),
                                     std::min((int32_t)READ32(ADD32(sp, 16)), (int32_t)READ32(ADD32(sp, 40))));
        const float px = options && top < 100 * 16 ? 6.0f : 30.0f;
        const float d = std::min(w, w * px * 16.0f / span);
        const float dir = flip ? -1.0f : 1.0f;                          // the texel's way going right
        auto texel = [&](int32_t at)
        { const float a = (float)(at - lo) / span; return flip ? u + w - w * a : u + w * a; };
        const uint32_t v0 = READ32(ADD32(sp, 64)), height = READ32(ADD32(sp, 80));
        int N = gallery ? 24 : picture ? 32 : options ? 12 : 16;
        const bool title = picture && g_sorHudSite == SA(0x13DF3Cu);
        int feather = gallery ? 12 : title ? 10 : picture ? 16 : 0; // inside the background, never the UI
        if (picture)
        {
            const uint32_t next = READ32(kPacketCursor), end = READ32(kPacketCursor + 4u);
            auto fits = [&] {
                const unsigned calls = 2u * ((gallery ? 4u : 3u) * (N + feather/2 + 1) + feather) + 1u;
                return next && next <= end && end - next >= calls * (0x48u + 2u * 0x10u);
            };
            if (gallery && !fits()) { N = 6; feather = 2; }
            if (!fits())
            {
                wideEvent("Menu haze fallback", "insufficient packet space");
                return;
            }
        }
        if (options && (!picture || rome))
            wideEvent(g_jumpMap ? "Rome map sides" : g_sorHudSite == SA(0x2FB1E0u) ? "Options sides" : "Salvos sides", "edge filter");
        for (int side = 0; side < 2; side++)
        {
            if (side == 0 ? lo > 16 : hi < W - 16)
                continue;
            const float t = texel(side == 0 ? 0 : W);   // the texel on the picture's edge
            if (picture)
            {
                // A Story-sized patch away from the border, not the full-height edge.
                // Average three four-row windows spanning half the image. Records in
                // this slot draw in reverse: half over half over opaque = 1:2:1.
                const int step = side ? -16 : 16, edge = (side ? W : 0) + inset * step;
                const float start = texel(edge + (gallery ? 8 : 16) * step);
                // Even at 32:9 the outermost tap must not reach the opposite matte.
                const int reach = gallery ? 8 + std::min(420, int(L * k / 16)) : 20;
                const float delta = texel(edge + reach * step) - start;
                const unsigned h = height & 65535u, rows = std::min(64u, h);
                auto smooth = [](float t) { return t*t*(3.0f-2.0f*t); };
                auto draw = [&](int a, int b, float ua, float ub, unsigned v, unsigned dv, float gain, float alpha) {
                    // a,b are distances outward from the join, in screen sixteenths.
                    const int xa = side ? W-L+a : L-b, xb = side ? W-L+b : L-a;
                    *ctx = before;
                    SET_GPR_U32(ctx, 7, xa);
                    SET_GPR_U32(ctx, 10, xb);
                    WRITE32(ADD32(sp, 8), (uint32_t)xa);
                    WRITE32(ADD32(sp, 32), (uint32_t)xb);
                    WRITE32(ADD32(sp, 56), (uint32_t)std::lround(std::min(ua, ub)));
                    WRITE32(ADD32(sp, 72), (uint32_t)std::max(1L, std::lround(std::fabs(ub-ua))));
                    WRITE32(ADD32(sp, 88), (side ? ua > ub : ub > ua) ? 0xFFFFFFFFu : 0u);
                    WRITE32(ADD32(sp, 64), v);
                    WRITE32(ADD32(sp, 80), dv);
                    uint32_t col = (uint32_t)std::lround((colour >> 24) * alpha) << 24;
                    for (int s = 0; s < 24; s += 8)
                        col |= (uint32_t)std::min(255L, std::lround(((colour >> s) & 255u) * gain)) << s;
                    WRITE32(ADD32(sp, 0x70), col);
                    g_sprTrans(rdram, ctx, rt);
                };
                auto haze = [&](int a, int b, float ua, float ub, float gain) {
                    if (gallery)
                    {
                        // Mirror the art at native scale. Four offset samples, all
                        // inside the UV rectangle. Reverse order gives weights
                        // 1/2, 1/4, 1/8, 1/8; RGB gains equalize them without
                        // dropping below half alpha. Keep the centre untouched.
                        const float dx = w / 512.0f;
                        const unsigned dy = h / 224u, dv = h - 6 * dy;
                        draw(a, b, ua-dx, ub-dx, v0, dv, gain*0.5f, 0.5f);
                        draw(a, b, ua+dx, ub+dx, v0+6*dy, dv, gain, 0.5f);
                        draw(a, b, ua-3*dx, ub-3*dx, v0+4*dy, dv, gain*2, 0.5f);
                        draw(a, b, ua+3*dx, ub+3*dx, v0+2*dy, dv, gain*2, 1.0f);
                        return;
                    }
                    for (unsigned tap : {2u, 1u, 3u})
                        draw(a, b, ua, ub, v0 + (h - rows) * tap / 4u, rows, gain, tap == 3 ? 1.0f : 0.5f);
                };
                g_sorPalBackdrop = true;
                // Start darkening at the join instead of a flat smoothstep shoulder.
                const float dim = gallery ? 0.45f : title ? 0.12f : rome ? 0.45f : 0.16f;
                for (int j = 0; j < N; ++j)
                {
                    const float distance = (j+0.5f)/N;
                    haze(L*j/N, L*(j+1)/N, start + delta*j/N, start + delta*(j+1)/N,
                         dim * (1.0f - (gallery ? 0.9f * smooth(distance) : title ? distance : smooth(distance))));
                }
                // Feather only the background's inner margin. Avoid low-alpha discard:
                // below half opacity, scale the two colours instead. One common haze
                // suffices beneath the brighter half of the transition.
                auto pos = [&](int i) { return -(int)(i * 16 / k); };
                for (int i = 0; i < feather; ++i)
                {
                    const float t = smooth((i+0.5f)/feather);
                    draw(pos(i+1), pos(i), texel(edge + (i+1)*step), texel(edge + i*step),
                         v0, height, std::min(1.0f, 2*t), std::max(0.5f, t));
                    if (i < feather/2)
                        haze(pos(i+1), pos(i), start, start, dim * 2*(1-t));
                }
                haze(pos(feather), pos(feather/2), start, start, dim);
                g_sorPalBackdrop = false;
                continue;
            }
            for (int j = 0; j < N; j++)
            {
                int32_t xa, xb;   // the band's left and right (not squeezed: 0..8192 is the whole screen)
                float tl, tr;     // the texels wanted there
                if (side == 0)
                {
                    xa = L - L * (j + 1) / N, xb = L - L * j / N;
                    tl = t + dir * d * (j + 1) / N, tr = t + dir * d * j / N;
                }
                else
                {
                    xa = W - L + L * j / N, xb = W - L + L * (j + 1) / N;
                    tl = t - dir * d * j / N, tr = t - dir * d * (j + 1) / N;
                }
                const float f = (j + 0.5f) / N;
                const float b = options ? 1.0f - f*f*(3.0f-2.0f*f) : 0.45f * std::pow(1.0f - f, 1.6f);
                uint32_t dark = colour & 0xFF000000u;
                for (int s = 0; s < 24; s += 8)
                    dark |= (uint32_t)((float)((colour >> s) & 0xFFu) * b) << s;
                const bool mirror = tl > tr;
                *ctx = before;
                SET_GPR_U32(ctx, 7, xa);
                SET_GPR_U32(ctx, 10, xb);
                WRITE32(ADD32(sp, 8), (uint32_t)xa);
                WRITE32(ADD32(sp, 32), (uint32_t)xb);
                WRITE32(ADD32(sp, 56), (keep[2] & 0xFFFF0000u) | ((uint32_t)std::lround(mirror ? tr : tl) & 0xFFFFu));
                WRITE32(ADD32(sp, 72), (keep[3] & 0xFFFF0000u) |
                                           ((uint32_t)std::max(1L, std::lround(std::fabs(tr - tl))) & 0xFFFFu));
                WRITE32(ADD32(sp, 88), mirror ? 0xFFFFFFFFu : 0u);
                g_sorPalBackdrop = true;
                // Records in one OT slot are drawn in reverse order. A half-alpha
                // sample goes on top of the original. Keep both inside this tile.
                const R5900Context band = *ctx;
                const unsigned inset = options ? (unsigned)(f * std::min(128u, (height & 65535u) / 4)) : 0;
                for (int pass = inset ? 1 : 0; pass >= 0; --pass)
                {
                    *ctx = band;
                    WRITE32(ADD32(sp, 64), v0 + (pass ? inset : 0));
                    WRITE32(ADD32(sp, 80), height - inset);
                    WRITE32(ADD32(sp, 0x70), pass ? (dark & 0xFFFFFFu) | (((dark >> 24) / 2) << 24) : dark);
                    g_sprTrans(rdram, ctx, rt);
                }
                g_sorPalBackdrop = false;
            }
        }
        WRITE32(ADD32(sp, 8), keep[0]);
        WRITE32(ADD32(sp, 32), keep[1]);
        WRITE32(ADD32(sp, 56), keep[2]);
        WRITE32(ADD32(sp, 64), v0);
        WRITE32(ADD32(sp, 80), height);
        WRITE32(ADD32(sp, 72), keep[3]);
        WRITE32(ADD32(sp, 88), keep[4]);
        WRITE32(ADD32(sp, 0x70), colour);
        *ctx = before;
    }
    // The story parchment's picture (classSTORY_TASK::image_entry: one record for the whole 512-wide page) is squeezed
    // to 4:3 like the rest of that page; its edges are then carried out on the black sides, darker and darker, as
    // sorSideFill does for the sprites (26/11, the author: «va fatta la sfocatura ai lati»). Each band is one more call
    // of the game's own function (it takes a record and links it), then its corners, texels and colour are written
    // again (record: colour +8, texels +0x18 +0x1C +0x30 +0x34, corners +0x20 +0x28 +0x38 +0x40).
    // The story page's "/ NEXT" (classMESSAGE::disp_char_sub's letters on its bottom line, y 180..224 of 224) came out
    // squeezed twice: on the 21:9 screen at 256 + (x - 256) * 0.316 instead of * 0.5625, so the bar sat left of NEXT
    // and the X on it (26/11, the author: «i tasti non combaciano ne con next ne con la barra, deve stare in mezzo ai
    // tasti»). The game's own layout is X / O NEXT (log of 26/11 13:14: X 344..368, bar 368..374, O 375..399, NEXT
    // 399..441, the buttons already right). Wide GPU now leaves low letters to GSState; keep the old CPU path.
    // classMESSAGE::centering (the films' subtitles, the memory card's lines) counts the line's last letter as 16 pixels (14)
    // whatever it is: a line that ends with a full stop hung to the left (26/12/2026, the author: the film looked off to
    // the right). The letter's true width instead. Records of 0x18 bytes: texel +8, x +0xC, the line's offset +0x14.
    PS2Runtime::RecompiledFunction g_centering = nullptr;
    void centering(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        PS2Runtime *runtime = rt;
        const uint32_t m = GPR_U32(ctx, 4), a = GPR_U32(ctx, 5), b = GPR_U32(ctx, 6);
        int more = 0;
        if (a && b >= a && b - a <= 0x18u * 200u)
        {
            const int box = (int)READ16(ADD32(m, 0x4F38)), counted = box * (int)((READ8(ADD32(b, 5)) & 15u) << 4) >> 3;   // 8: films, 7: memory card
            // a line can end with a space, a record too: back to the last letter that shows. Some notices (Caesar's funeral)
            // end a line with wide Japanese spaces to push it to the left (29/12/2026, the author: «of the will.» stood out
            // there): a run of the same wide sign is that, its records are passed over.
            uint32_t from = b;
            const auto wide = [&](uint32_t p) { return (READ8(ADD32(p, 5)) & 15u) == (READ8(ADD32(b, 5)) & 15u) && READ32(ADD32(p, 8)) == READ32(ADD32(b, 8)); };
            if ((READ8(ADD32(b, 5)) & 15u) == 2u)
                while (from > a && wide(from)) from -= 0x18u;
            for (uint32_t p = from; more == 0 && box >= 4 && box <= 12 && counted == (from != b ? 4 : 2) * box && p >= a && from - p <= 3u * 0x18u; p -= 0x18u)
            {
                const uint32_t uv = READ32(ADD32(p, 8)), u = uv & 0xFFFFu, v = uv >> 16;
                const float step = u % 10u || v % 20u ? 0.0f : sorLetterStep((int)(u / 10u + v / 20u * 50u));
                if (step > 0.0f)
                {
                    const int after = (int)(int16_t)READ16(ADD32(b, 0xC)) - (int)(int16_t)READ16(ADD32(p, 0xC));
                    more = (int)std::lround(((float)(after + counted) + 0.5f - (1.0f + (step - 1.0f) * (float)box / 8.0f)) / 2.0f);
                    break;
                }
            }
        }
        // The centre moves only for this call. Not the letters afterwards: the function can come back half-way (another
        // thread's turn) and write its own offsets over them later. It reads the centre once, at its start.
        const uint16_t centre = READ16(ADD32(m, 0x4F1E));
        WRITE16(ADD32(m, 0x4F1E), (uint16_t)(centre + more));
        g_centering(rdram, ctx, rt);
        WRITE16(ADD32(m, 0x4F1E), centre);
    }
    PS2Runtime::RecompiledFunction g_loadSub = nullptr;
    bool g_loadPage = false, g_loadBand = false, g_loadWide = false; // loadSub below
    uint32_t g_loadRec[5] = {};                                      // colour, first and last texel, corner, size
    // MSG1 command 0x11 sets attribute bits 8..11. At the main sprite call
    // s4 still holds that index and the record holds the disc's RGB multiplier.
    static uint32_t messageInk(uint32_t index, uint32_t rgb, bool paper, bool ivory)
    {
        const uint32_t normal = paper ? 0x050E1Du : ivory ? 0x5E696Fu : 0x808080u;
        // Plain/reset inks, neutral shades, and the non-palette slot after 14.
        if (index == 0 || index == 7 || index >= 12) return normal;
        // the author's colours, chosen on his page (28/12/2026), {elsewhere, on paper}. The disc's table (0x441400, 32 bytes an
        // index) gives each index its blend too: 1, 2, 4, 9 are SUBTRACTED from the paper, so there its blue is orange and
        // its pink green; 6, the instructions' titles, is painted yellow with eight black copies around it (0x648 below).
        struct Ink { uint32_t index, dark, paper; };
        static constexpr Ink inks[] = {{1, 0xDF8000, 0x10205C},   // objects
                                       {2, 0xFF6080, 0x0F4A16},   // names and clues
                                       {4, 0x40BF9F, 0x5C0C00},   // categories
                                       {6, 0xFDFD00, 0xC8BC00},   // titles
                                       {9, 0x10205C, 0x5C0C00}};  // buttons
        for (const Ink &i : inks)
            if (i.index == index)
            {   // GS 128 = full
                const uint32_t c = paper ? i.paper : i.dark;
                const auto gs = [](uint32_t v) { return ((v & 255u) * 128u + 127u) / 255u; };
                return gs(c >> 16) | (gs(c >> 8) << 8) | (gs(c) << 16);
            }
        const unsigned r = rgb & 255u, g = (rgb >> 8) & 255u, b = (rgb >> 16) & 255u;
        const unsigned peak = std::max(r, std::max(g, b));
        if (!peak) return normal;
        // Scale all channels together. On dark backgrounds add a neutral floor
        // for saturated reds/blues; GS 128 means full white on a white glyph.
        const auto channel = [=](unsigned c) {
            return (paper ? 0u : 42u) + (c * (paper ? 46u : 86u) + peak / 2) / peak;
        };
        return channel(r) | (channel(g) << 8) | (channel(b) << 16);
    }

    // OT_entry prepends the address, not the contents. Give the shadows their own
    // three frames of records, disjoint from pageSides, the packet cursor and stacks.
    // 31/12/2026: 0x14000 a frame (465 letters) ended before the last lines of the long story pages (the author, "Chariot
    // Racing" and "Northern Rome", USA): now 744. Two frames are in what was the end of the runtime's heap, which hardly
    // uses its start; 0x74000..0x80000 stays free, the game's own kernel patches are written at 0x75000.
    constexpr uint32_t shadowPage = 0x20000u;
    constexpr uint32_t shadowAt[3] = {0x00034000u, 0x00054000u, kSidesMemoryEnd};
    uint32_t shadowStrength()
    {
        static const uint32_t value = [] {
            const char *s = std::getenv("SOR_TEXT_SHADOW");
            char *end = nullptr;
            const long n = s ? std::strtol(s, &end, 10) : 100;
            return s && (s == end || *end) ? 100u : (uint32_t)std::clamp(n, 0L, 300L);
        }();
        return value;
    }

    void paperShadow(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime,
                     uint32_t slot, uint32_t clamp, uint32_t glyph, bool edge)
    {
        // edge (29/12/2026, the author: «ci vuole un tratto nero intorno»): eight black copies all around instead of the two
        // light ones, for the white words over the game's picture. {x, y} in 1/16; a line of y is as tall as 1.7 pixels of x.
        static constexpr int at[8][2] = {{12, 0}, {-12, 0}, {0, 7}, {0, -7}, {8, 5}, {-8, 5}, {8, -5}, {-8, -5}};
        const uint32_t copies = edge ? 8 : 2, bytes = 32 + copies * 72;
        constexpr uint32_t tag = 0x80000000u;
        static uint32_t frame = ~0u, used = 0, head = 0, tail = 0;
        if (frame != g_sorHudFrame)
        {
            frame = g_sorHudFrame;
            used = head = tail = 0;
        }
        // Only a complete disp_char_sub chain: CLAMP -> TEST -> ink -> two resets.
        const uint32_t test = clamp - 16, reset = glyph - 32;
        static bool told = false;
        if (used + bytes > shadowPage - 160u && !told)   // the last 160 bytes: lowFirstLetter
            told = true, std::cout << "[sor] text shadows: no more room in this picture" << std::endl;
        if (used + bytes > shadowPage - 160u || READ32(slot) != clamp || READ32(clamp) != (tag | test) ||
            READ32(test) != (tag | glyph) || READ32(glyph) != (tag | (glyph - 16)) ||
            READ32(glyph - 16) != (tag | reset)) return;
        const uint32_t alpha = edge ? READ32(glyph + 8) >> 24 : ((READ32(glyph + 8) >> 24) * shadowStrength() + 320) / 640;
        if (!alpha) return;
        const uint32_t base = shadowAt[frame % 3] + used;
        if (!used && !head)
        {
            static bool logged = false;
            if (!logged) std::printf("[sor] paper shadow: %u\n", shadowStrength());
            logged = true;
        }
        used += bytes;
        auto copy = [&](uint32_t dst, uint32_t src, uint32_t size) {
            for (uint32_t i = 4; i < size; i += 4) WRITE32(dst + i, READ32(src + i));
            WRITE32(dst, tag | (dst + size));
        };
        copy(base, clamp, 16);
        copy(base + 16, test, 16);
        WRITE32(base + 24, 0x5000Du); // pass faint texels; ink restores its own TEST
        // The GS narrows letters starting at row 185. The tutorial starts at
        // 184.5: crossing that line would squeeze the shadow but not its ink.
        constexpr uint32_t low = 0x7900u + 185u * 16u;
        uint32_t top = 65535u;
        for (uint32_t off : {0x20u, 0x28u, 0x38u, 0x40u})
            top = std::min<uint32_t>(top, READ32(glyph + off) >> 16);
        // It narrows a whole draw by its highest letter: the s of "team's" and the one of "statues" under it made one draw and
        // the second shadow stayed out, far on the left. Another test for the low ones: never the same draw (30/12/2026).
        if (top >= low)
            WRITE32(base + 24, 0x5001Du);
        for (uint32_t i = 0; i < copies; ++i)
        {
            const uint32_t dst = base + 32 + 72 * i;
            copy(dst, glyph, 72);
            WRITE32(dst + 4, (READ32(dst + 4) & ~0x7F800u) | 0x22000u);
            WRITE32(dst + 8, edge ? alpha << 24 : ((i ? (alpha + 1) / 2 : alpha) << 24) | 0x637880u);
            for (uint32_t off : {0x20u, 0x28u, 0x38u, 0x40u})
            {
                const uint32_t xy = READ32(glyph + off);
                if (edge)
                {   // the first row stays on its own side of line 185, as below
                    const int x = (int)(xy & 65535u) + at[i][0], y0 = (int)(xy >> 16);
                    int y = y0 + at[i][1];
                    if ((uint32_t)y0 == top) y = top < low ? std::min(y, (int)low - 1) : std::max(y, (int)low);
                    WRITE32(dst + off, ((uint32_t)x & 65535u) | (uint32_t)y << 16);
                    continue;
                }
                uint32_t dy = i ? 16u : 8u;
                if (top < low && (xy >> 16) == top) dy = std::min(dy, low - 1u - top);
                WRITE32(dst + off, ((xy + (i ? 12u : 6u)) & 65535u) | ((xy & 0xFFFF0000u) + (dy << 16)));
            }
        }
        // Move the previous contiguous shadow run ahead of this letter too.
        // Never reorder unrelated graphics or draw a neighbour's shadow over ink.
        const uint32_t last = base + 32 + 72 * (copies - 1);
        if (head && READ32(reset) == (tag | head))
        {
            WRITE32(reset, READ32(tail));
            WRITE32(last, tag | head);
        }
        else tail = last;
        WRITE32(tail, tag | clamp);
        WRITE32(slot, base);
        head = base;
    }

    // The first low letter of a frame (a subtitle's first one) is the last of the list to be drawn: in the French films
    // sor-gs.dll did not narrow it, "J        'ai entendu" (31/12/2026). An unseen copy of it (alpha 0, its own alpha test, so never
    // the same draw) goes on the list next to it. SOR_LOW_FIRST=0: none; 2: drawn before the letter (tests).
    void lowFirstLetter(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime, uint32_t slot, uint32_t clamp, uint32_t glyph)
    {
        static const int mode = [] { const char *e = std::getenv("SOR_LOW_FIRST"); return e ? std::atoi(e) : 1; }();
        constexpr uint32_t tag = 0x80000000u;
        const uint32_t test = clamp - 16, back = glyph - 16, reset = glyph - 32;
        if (mode <= 0 || READ32(slot) != clamp || READ32(clamp) != (tag | test) || READ32(test) != (tag | glyph) ||
            READ32(glyph) != (tag | back) || READ32(back) != (tag | reset))
            return;
        const uint32_t base = shadowAt[g_sorHudFrame % 3] + shadowPage - 160u;
        uint32_t at = base;
        auto copy = [&](uint32_t src, uint32_t size) {
            for (uint32_t i = 4; i < size; i += 4) WRITE32(at + i, READ32(src + i));
            WRITE32(at, tag | (at + size));
            at += size;
        };
        copy(clamp, 16);
        copy(test, 16);
        WRITE32(base + 24, 0x500ADu);
        copy(glyph, 72);
        WRITE32(base + 32 + 8, 0u);
        copy(back, 16);
        copy(reset, 16);
        if (mode == 2)
        {
            WRITE32(at - 16, tag | clamp);
            WRITE32(slot, base);
            return;
        }
        WRITE32(at - 16, READ32(reset));
        WRITE32(reset, tag | base);
    }

    void primEntry(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        PS2Runtime *runtime = rt;
        // The violence notice after the language screen (classPALSELECT_TASK::trans_alert_disp 0x32AB00): its picture is a
        // plain sprite, a kind the lists of pc/widescreen_gen.py do not know, so it stayed as wide as the screen, stretched
        // (1/1/2027, seen in 21:9 in a hidden run). 4:3 in the middle like the other pages, black at the sides.
        if (GPR_U32(ctx, 31) == SA(0x32AB00u) + 0x160u && sorWidescreenOn())
        {
            const uint32_t r = GPR_U32(ctx, 5), at = READ32(ADD32(r, 0x20)), size = READ32(ADD32(r, 0x28));
            const float k = sorSuperwideOn() ? 8.0f / 3.0f : sorUltrawideOn() ? 16.0f / 9.0f : 4.0f / 3.0f;
            const int x = (int)(at & 0xFFFFu) - 0x8000, w = (int)(size & 0xFFFFu);
            WRITE32(ADD32(r, 0x20), (at & 0xFFFF0000u) | (uint32_t)(0x8000 + (int)std::lround(x / k)));
            WRITE32(ADD32(r, 0x28), (size & 0xFFFF0000u) | (uint32_t)std::lround(w / k));
            const uint32_t table = GPR_U32(ctx, 4), slot = GPR_U32(ctx, 6);
            const R5900Context entry = *ctx;
            g_primEntry(rdram, ctx, rt);
            if (!sorGpuDrawsWindow() || sorGpuWideWindow())
            {
                const R5900Context after = *ctx;
                *ctx = entry;
                g_alertSides = true;
                pageSides(rdram, ctx, rt, table, slot + 1, 0);
                g_alertSides = false;
                *ctx = after;
            }
            return;
        }
        static const uint32_t mesLo = SA(0x215120u), mesHi = mesLo + (0x215878u - 0x215120u);
        const uint32_t ra = GPR_U32(ctx, 31), rec = GPR_U32(ctx, 5);
        // The crowd's gauge in HD (28/12/2026, the author's picture). spr_gp_disp takes a quarter of a texel off every side of a
        // piece: where the frame's two pieces meet half a texel was missing, a step in the metal at 6X. The coloured fill ended
        // one fine pixel above the lower bar: a dotted line. Each piece also comes with its own CLAMP (region, whole texels),
        // which stopped the reading half a texel before the joint: one texel wider there, where the drawing goes on.
        // SOR_GAUGE_SEAM=0 puts the game's own back.
        static const bool seam = [] { const char *e = std::getenv("SOR_GAUGE_SEAM"); return !(e && *e == '0'); }();
        if (seam && ra == kSprTrans + 0x38Cu && g_sorHudSite == SA(0x207490u))
        {   // minU 4, maxU 14, minV 24, maxV 34
            const uint64_t c = READ32(ADD32(rec, 8)) | (uint64_t(READ32(ADD32(rec, 12))) << 32);
            auto region = [](uint64_t u0, uint64_t u1, uint64_t v0, uint64_t v1) { return 10u | (u0 << 4) | (u1 << 14) | (v0 << 24) | (v1 << 34); };
            const uint64_t w = c == region(96, 159, 0, 31) ? region(96, 159, 0, 32) : c == region(0, 159, 32, 71) ? region(0, 159, 31, 71) : c;
            if (w != c)
            {
                WRITE32(ADD32(rec, 8), uint32_t(w));
                WRITE32(ADD32(rec, 12), uint32_t(w >> 32));
            }
        }
        if (seam && (READ32(ADD32(rec, 4)) & 255u) == 0x54u)
        {
            const uint32_t a = READ32(ADD32(rec, 0x18)), z = READ32(ADD32(rec, 0x34));
            if (ra == kSprTrans + 0x2BCu && g_sorHudSite == SA(0x207490u))
            {
                if (a == 0x00040604u && z == 0x01FC09FCu) // the horn's tip; its left edge on the lower piece's own scale
                {
                    WRITE32(ADD32(rec, 0x18), 0x000405FFu);
                    WRITE32(ADD32(rec, 0x30), 0x020005FFu);
                    WRITE32(ADD32(rec, 0x34), 0x020009FCu);
                }
                else if (a == 0x02040004u && z == 0x047C09FCu)
                {
                    WRITE32(ADD32(rec, 0x18), 0x02000004u);
                    WRITE32(ADD32(rec, 0x1C), 0x020009FCu);
                }
            }
            else if (ra >= SA(0x207490u) && ra < SA(0x208AC0u) && a == 0x04800000u && (z >> 16) == 0x800u)
                for (uint32_t off : {0x38u, 0x40u})
                {
                    const uint32_t xy = READ32(ADD32(rec, off));
                    WRITE32(ADD32(rec, off), xy + (6u << 16));
                }
        }
        if (markerCount >= 0 && ra == kSprTrans + 0x2BCu && (READ32(rec + 4u) & 255u) == 0x54u)
        {
            if (markerCount < 4) markerRecords[markerCount] = rec;
            ++markerCount;
            markerTable = GPR_U32(ctx, 4);
            markerSlot = GPR_U32(ctx, 6);
        }
        // The light streaks behind the arena's words (2 Chain!, Domino Effect, 440 Salvos!): classCOCKPIT::level_disp_trans lays
        // one thin band of the HUD sheet (texels 480..560 x 48..80 in 1/16, grey 4F4F4F) under each row. In the original too;
        // the author wants to see the words without (28/12/2026). SOR_HIT_BANDS=1 brings them back.
        static const bool bands = [] { const char *e = std::getenv("SOR_HIT_BANDS"); return e && *e == '1'; }();
        if (!bands && ra >= SA(0x207490u) && ra < SA(0x208AC0u) && (READ32(ADD32(rec, 4)) & 255u) == 0x56u &&
            READ32(ADD32(rec, 0x18)) == 0x01E00030u && READ32(ADD32(rec, 0x1C)) == 0x02300050u && (READ32(ADD32(rec, 8)) & 0xFFFFFFu) == 0x4F4F4Fu)
            return ctx->pc = ra, void();
        if (sidePage(g_inMenu))
            g_pageEdge = true;
        if (g_picWatch)
            g_picTable = GPR_U32(ctx, 4), g_picSlot = GPR_U32(ctx, 6);
        if (g_loadPage && ra >= SA(0x33CA60u) && ra < SA(0x33CC40u))
        {   // loadSub: the page's picture (colour +8, texels +0x18 +0x1C, corner +0x20, size +0x28), or a band of its haze
            if (g_loadBand)
            {
                WRITE32(ADD32(rec, 8), g_loadRec[0]);
                WRITE32(ADD32(rec, 0x18), g_loadRec[1]);
                WRITE32(ADD32(rec, 0x1C), g_loadRec[2]);
                WRITE32(ADD32(rec, 0x20), g_loadRec[3]);
                WRITE32(ADD32(rec, 0x28), g_loadRec[4]);
                g_primEntry(rdram, ctx, rt);
                return;
            }
            const uint32_t xy = READ32(ADD32(rec, 0x20)), wh = READ32(ADD32(rec, 0x28));
            const int32_t left = (int32_t)(xy & 65535u) - 0x7000, right = left + (int32_t)(wh & 65535u);
            if (left <= 16 && right >= 511 * 16)
            {
                g_loadWide = true;
                g_loadRec[0] = READ32(ADD32(rec, 8));
                g_loadRec[1] = READ32(ADD32(rec, 0x18));
                g_loadRec[2] = READ32(ADD32(rec, 0x1C));
                g_loadRec[3] = xy;
                g_loadRec[4] = wh;
            }
        }
        // SAVELOAD::disp_sub also emits unblended 0x16 rectangles. The generated
        // hook handles 0x56 only; never process a blended rectangle twice.
        // select_cursor_disp builds the search cursor and the two panel halves
        // directly, not via spr_gp_disp. Kind D6 has the same xy/wh layout.
        // Use the row text's centre and gameplay gate, never a world marker.
        // The cursor (Take Toga, Drag, Wake) touched the word: 4 pixels more to the left (29/12/2026).
        if (ra == SA(0x201D9Cu) && (READ32(ADD32(rec, 4)) & 255u) == 0xD6u && sorLettersOwn(10, 20))
            WRITE32(ADD32(rec, 32), READ32(ADD32(rec, 32)) - 4u * 16u);
        const bool searchPanel = (ra == SA(0x201D9Cu) || ra == SA(0x201E70u) || ra == SA(0x201F2Cu)) &&
                                 sorWidescreenOn() && (READ32(ADD32(rec, 4)) & 255u) == 0xD6u;
        // The chariot race (31/12/2026, the author's picture): the horse's red bar (entry00_life_gauge) and the sign of
        // race_mode_disp are D6 records too, nobody narrowed them: the red bar went over the frame.
        const uint32_t raceSite = !sorWidescreenOn() || (READ32(ADD32(rec, 4)) & 255u) != 0xD6u ? 0u
                                  : ra == SA(0x2109B8u) || ra == SA(0x210FC0u) ? SA(0x20F400u)
                                  : ra == SA(0x20D024u) || ra == SA(0x20D138u) ? SA(0x20CDA0u) : 0u;
        if (searchPanel || raceSite || (sorMenu43() && ra >= SA(0x33CA60u) && ra < SA(0x33CC40u) && (READ32(ADD32(rec, 4)) & 255u) == 0x16u))
        {
            const uint32_t xy = READ32(ADD32(rec, 32)), wh = READ32(ADD32(rec, 40));
            const int32_t left = (int32_t)(xy & 65535u) - 0x7000, right = left + (int32_t)(wh & 65535u);
            int32_t rect[4] = {left, right, left, right};
            if (raceSite ? sorHudSqueezeAt(raceSite, rect) : searchPanel ? sorHudSqueezeAt(mesLo, rect) : sorHudSqueeze(rect))
            {
                WRITE32(ADD32(rec, 32), (xy & 0xFFFF0000u) | ((rect[0]+0x7000) & 65535u));
                WRITE32(ADD32(rec, 40), (wh & 0xFFFF0000u) | ((rect[1]-rect[0]) & 65535u));
            }
        }
        // His letters with their own colour (16/12/2026, all of them since 24/12/2026: «se scelgo il bianco deve risultare
        // bianco»). The printer tints each letter with a colour of its table (0x441400 + index * 32), draws it 3/4 opaque
        // and, on parchment, darkens the paper instead of painting it (blend bits 0x1000). For a font of his
        // (sor_mods.cpp, sorLettersOwn) the letter's sprite (this call, offset 0x448 of disp_char_sub) gets the plain
        // blend with the picture's alpha, 0x80 = the picture's own colour, and only the game's fading of the alpha is kept. The eight dark copies
        // around it (offset 0x648) are left out: the edge is in the picture. The alpha test lets that soft edge pass.
        // SOR_LETTERS_TINT=1 brings back the game's colours.
        static const bool tint = [] { const char *e = std::getenv("SOR_LETTERS_TINT"); return e && *e == '1'; }();
        static uint32_t shadowGlyph = 0;
        static bool shadowEdge = false;
        if (ra == mesLo + 0x448u)
        {
            shadowGlyph = 0;
            shadowEdge = false;
            g_letterTable = GPR_U32(ctx, 4);
        }
        // The list is drawn from the last record to the first: the alpha test a letter gets is the one put in after it.
        if (ra == mesLo + 0x694u)
        {
            if (g_letterLow && READ32(ADD32(rec, 8)) == 0x5008Du)
                WRITE32(ADD32(rec, 8), 0x5009Du);
            g_letterLow = false;
        }
        if (!tint && ra == mesLo + 0x214u && READ32(ADD32(rec, 8)) == 0x5020Bu)
        {   // this letter's box: its texels are still in $s1, $s2 and the stack here
            const uint32_t sp = GPR_U32(ctx, 29);
            const int w = (int)((READ32(ADD32(sp, 0x1E0)) & 65535u) - (GPR_U32(ctx, 17) & 65535u)) / 16 + 1,
                      h = (int)((READ32(ADD32(sp, 0x1D0)) & 65535u) - (GPR_U32(ctx, 18) & 65535u)) / 16 + 1;
            if (w > 0 && w <= 64 && h > 0 && h <= 64 && sorLettersOwn(w, h))
                WRITE32(ADD32(rec, 8), 0x5001Bu);
        }
        if (!tint && (ra == mesLo + 0x448u || ra == mesLo + 0x648u) && (READ32(ADD32(rec, 4)) & 0xFFu) == 0x54u)
        {
            const uint32_t t0 = READ32(ADD32(rec, 0x18)), t1 = READ32(ADD32(rec, 0x34));
            const int bw = (int)((t1 & 0xFFFFu) - (t0 & 0xFFFFu)) / 16 + 1, bh = (int)((t1 >> 16) - (t0 >> 16)) / 16 + 1;
            if (bw > 0 && bw <= 64 && bh > 0 && bh <= 64 && sorLettersOwn(bw, bh))
            {
                static bool title = false; // the letter these copies belong to is one of a title (index 6)
                if (ra == mesLo + 0x648u && !title)
                    return ctx->pc = ra, void();
                // Light replacement paper also needs direct ink: the original
                // subtractive blend would turn a green highlight into its opposite.
                const uint32_t sp = GPR_U32(ctx, 29);
                const bool box = READ32(ADD32(sp, 0x90)) == mesLo + (0x2159B8u - 0x215120u) &&
                                  READ32(ADD32(sp, 0x240 + 0x80)) == mesLo + (0x217FC0u - 0x215120u) &&
                                  hasMessageBox(rdram, ctx, rt, READ32(ADD32(sp, 0x40)));
                const bool talk = box && (READ32(ADD32(rec, 4)) & 0x7000u) == 0x1000u;
                const bool edge = ra == mesLo + 0x648u;
                const uint32_t index = edge ? 6u : GPR_U32(ctx, 20); // in the copies' loop s4 is their count
                title = index == 6;
                // The game puts the copies 2 pixels aside and 1 above or below, made for its thin letters: under ours they are
                // a black blot (the author's picture, 28/12). Three eighths of that is a thin edge.
                static uint32_t corner[4] = {};
                static constexpr uint32_t at[4] = {0x20u, 0x28u, 0x38u, 0x40u};
                for (int i = 0; title && i < 4; i++)
                {
                    const uint32_t xy = READ32(ADD32(rec, at[i]));
                    if (!edge)
                    {
                        corner[i] = xy;
                        continue;
                    }
                    const int x0 = (int)(corner[i] & 65535u), y0 = (int)(corner[i] >> 16);
                    const int dx = (int)(xy & 65535u) - x0, dy = (int)(xy >> 16) - y0;
                    if (std::abs(dx) <= 32 && std::abs(dy) <= 32)
                        WRITE32(ADD32(rec, at[i]), (uint32_t)((x0 + dx * 3 / 8) & 65535) | (uint32_t)((y0 + dy * 3 / 8) & 65535) << 16);
                }
                const bool highlight = index > 0 && index < 12 && index != 7;
                // A suspended story task can leave g_inMenu set after the page is
                // gone. Trust a boxed paper line again once no menu is being drawn.
                // Unboxed paper labels (e.g. the camp name in the HUD) are not prose.
                const bool savePaper = g_sorHudFrame - g_savePaperFrame <= 1u || g_sorHudFrame - g_briefingPaperFrame <= 1u;
                const bool reading = sorStoryOn() || savePaper || (box && (!g_inMenu || !sorMenuPageOn()));
                if (talk && sorCartaChiara() && !highlight)
                {
                    if (reading && !sorStoryOn() && shadowStrength()) shadowGlyph = rec;
                    const uint32_t c = READ32(ADD32(rec, 8));
                    WRITE32(ADD32(rec, 8), (c & 0xFF000000u) | ((c & 255u) * 27 / 32) | (((c >> 8) & 255u) * 27 / 32) << 8 |
                                               (((c >> 16) & 255u) * 27 / 32) << 16);
                }
                else
                {
                    // the text's own fading: 0x60 is a text wholly there
                    const uint32_t a = std::min<uint32_t>(0x80u, ((READ32(ADD32(GPR_U32(ctx, 29), 0xA0)) & 255u) * 4 + 2) / 3);
                    // The letters' pictures are white: the colour is given here (26/12/2026, the author, chosen on the preview:
                    // dark brown #3a1c0a on paper). Where the game darkens what is under the letter it writes on paper;
                    // use that same ink on the story parchment, except for the bottom / NEXT prompt.
                    const bool story = sorStoryOn();
                    const int top = (int)(READ32(rec + 0x20u) >> 16) - 0x7900;
                    const bool paper = story ? !(top >= 180 * 16 && top < 224 * 16)
                                             : (READ32(ADD32(rec, 4)) & 0x7000u) == 0x1000u;
                    const bool ivory = !paper && (story || box); // box: sp + 0x40 is a message only on that path (30/12/2026)
                    // ALPHA of the GS = bits 11..18: picture over what is there, by the picture's own alpha (0x44)
                    WRITE32(ADD32(rec, 4), (READ32(ADD32(rec, 4)) & ~0x7F800u) | 0x22000u);
                    const uint32_t ink = edge ? 0u : messageInk(index, READ32(ADD32(rec, 8)), index == 6 ? box || story : paper, ivory);
                    WRITE32(ADD32(rec, 8), (a << 24) | ink);
                    if (!title && reading && paper && shadowStrength()) shadowGlyph = rec;
                    // White words over the game's picture: what Octavian says ("Hey!"), the menu on a body. SOR_TEXT_EDGE=0: none
                    static const bool black = [] { const char *e = std::getenv("SOR_TEXT_EDGE"); return !(e && *e == '0'); }();
                    if (black && !title && !edge && !paper && !ivory && !sorMenuPageOn()) shadowGlyph = rec, shadowEdge = true;
                }
            }
        }
        // SOR_LETTERS_LOG=1 (16/12/2026): what goes to the screen for each letter (its settings and colours)
        static const bool lettersLog = [] { const char *e = std::getenv("SOR_LETTERS_LOG"); return e && *e == '1'; }();
        static int lettersLines = 0;
        if (lettersLog && ra >= mesLo && ra < mesHi && lettersLines < 600)
        {
            lettersLines++;
            std::printf("[sor] letter prim site %x:", ra - mesLo);
            for (uint32_t o = 0; o < 0x70; o += 8)
                std::printf(" %08x%08x", READ32(ADD32(rec, o + 4)), READ32(ADD32(rec, o)));
            std::printf("\n");
        }
        // Both glyph passes of MESSAGE::disp_char_sub are textured triangle strips,
        // not GS sprites. Never interpret arbitrary HUD records as TEX_INFO pointers.
        const bool message = ra >= mesLo && ra < mesHi;
        const bool wideGpu = message && sorWidescreenOn() && sorGpuWideWindow();
        bool delegate = false;
        if ((ra == mesLo + 0x448u || ra == mesLo + 0x648u) &&
            (READ32(ADD32(rec, 4)) & 255u) == 0x54u && (wideGpu || backTrace()))
        {
            static const bool loading = [] { const char *e = std::getenv("SORGS_LOADING43"); return !e || *e != '0'; }();
            const uint32_t xy = READ32(ADD32(rec, 0x20));
            int y = int(xy >> 16) - 0x7900;
            for (uint32_t o : {0x28u, 0x38u, 0x40u})
                y = std::min(y, int(READ32(ADD32(rec, o)) >> 16) - 0x7900);
            enum Gate { GPU, Loading, Row, Base, Sheet, Pass };
            Gate gate = !wideGpu ? GPU : !loading ? Loading : y < 185 * 16 ? Row : Pass;
            unsigned sheet = 0;
            if (gate == Pass)
            {
                // draw_tag_make -> get_tex0: 24 bytes per TEX_INFO, TBP0 in bits 0..13.
                const uint32_t base = READ32(ADD32(rec, 0x10)), index = READ32(ADD32(rec, 0x14)) & 65535u;
                if (!base) gate = Base;
                else if ((sheet = READ32(ADD32(base, 24u * index)) & 0x3FFFu) != 0x2320u) gate = Sheet;
            }
            delegate = gate == Pass;
            // sor-gs.dll squeezes these low letters a whole draw at a time, by its highest one. Two equal letters next to
            // each other in the list make one draw: the K of OK and the K that starts "Knock down the legions..." went
            // together and the K of OK stayed out, over BACK (26/12/2026, the author, Chariots of Ire). A low letter gets
            // an alpha test one step stricter than the others': not the same state, so never the same draw.
            if (ra == mesLo + 0x448u)
                g_letterLow = delegate;
            if (backTrace())
            {
                // EE saved return addresses: disp_char_sub -> print_move_sub ->
                // mess_print/print_move, or disp_char_sub -> disp -> queue_move.
                const uint32_t sp = GPR_U32(ctx, 29), pen = READ32(ADD32(sp, 0x90));
                uint32_t caller = pen;
                const char *route = "disp_char_sub";
                if (pen == SA(0x216FC4u))
                {
                    caller = READ32(ADD32(sp, 0x240 + 0xB0));
                    route = "print_move_sub";
                    if (caller == mesLo + (0x2184D4u - 0x215120u))
                    {
                        route = "mess_print";
                        caller = READ32(ADD32(sp, 0x240 + 0x130 + 0x90));
                    }
                    else if (caller == mesLo + (0x2171B0u - 0x215120u))
                    {
                        route = "print_move";
                        caller = READ32(ADD32(sp, 0x240 + 0x130 + 0x50));
                    }
                    else if (caller == mesLo + (0x218388u - 0x215120u))
                    {
                        route = "get_print_size";
                        caller = READ32(ADD32(sp, 0x240 + 0x130 + 0x20));
                    }
                }
                else if (pen == mesLo + (0x2159B8u - 0x215120u))
                {
                    route = "disp";
                    caller = READ32(ADD32(sp, 0x240 + 0x80));
                    if (caller == mesLo + (0x217FC0u - 0x215120u))
                    {
                        route = "queue_move";
                        caller = READ32(ADD32(sp, 0x240 + 0x90 + 0x60));
                    }
                }
                static const char *const why[] = {"no wide GPU", "loading off", "y", "null base", "sheet", "pass"};
                const bool recent = g_sorHudFrame == lastMenuFrame;
                // Collapse repeated letters on a line, not all screens sharing the printer.
                static unsigned frame = ~0u;
                static std::unordered_map<uint64_t, bool> rows;
                if (frame != g_sorHudFrame) { rows.clear(); frame = g_sorHudFrame; }
                const uint64_t key = (uint64_t(caller) << 32) | (uint64_t(gate) << 24) |
                                     (uint64_t(ra == mesLo + 0x648u) << 16) | uint16_t(y);
                if (rows.emplace(key, true).second)
                    std::printf("[back] %s frame=%u last=%s task=%08x route=%s caller=%08x ra=%08x kind=54 xy=%08x y16=%d sheet=%04x\n",
                                why[gate], g_sorHudFrame, recent ? lastMenu : "none", recent ? lastTask : 0u,
                                route, caller, ra, xy, y, sheet);
            }
        }
        if (message && sorStory43() && (READ32(ADD32(rec, 4)) & 0xFFu) == 0x54u)
        {
            const int32_t y = (int32_t)(READ32(ADD32(rec, 0x20)) >> 16) - 0x7900;
            if (y >= 180 * 16 && y < 224 * 16)
            {
                // Keep story_next_x in original page units. On wide GPU a single
                // squeeze remains, including when SORGS_LOADING43 is disabled.
                const float k = wideGpu ? 1.0f : sorSuperwideOn() ? 8.0f / 3.0f : sorUltrawideOn() ? 16.0f / 9.0f : 4.0f / 3.0f;
                static const uint32_t off[4] = {0x20u, 0x28u, 0x38u, 0x40u};
                for (uint32_t o : off)
                {
                    const uint32_t wd = READ32(ADD32(rec, o));
                    const int32_t x = (int32_t)(wd & 0xFFFFu) - 0x7000, nx = 256 * 16 + (int32_t)((float)(x - 256 * 16 + sorTuning().storyNextX * 16) * k);
                    WRITE32(ADD32(rec, o), (wd & 0xFFFF0000u) | ((uint32_t)(nx + 0x7000) & 0xFFFFu));
                }
            }
        }
        const bool previous = g_dllLetter, oldBox = g_boxLetter;
        g_boxLetter = false;
        if (message && !delegate && sorWidescreenOn() && !sorPalselectOn() &&
            (!sorGpuDrawsWindow() || wideGpu) && (READ32(ADD32(rec, 4)) & 255u) == 0x54u)
        {
            // Only queue_move -> disp -> disp_char_sub. Saved s4 is disp's this.
            // Unboxed subtitles and print_move_sub must not inherit this override.
            const uint32_t sp = GPR_U32(ctx, 29);
            if (READ32(ADD32(sp, 0x90)) == mesLo + (0x2159B8u - 0x215120u) &&
                READ32(ADD32(sp, 0x240 + 0x80)) == mesLo + (0x217FC0u - 0x215120u))
            {
                const uint32_t msg = READ32(ADD32(sp, 0x40));
                g_boxLetter = hasMessageBox(rdram, ctx, rt, msg);
            }
        }
        g_dllLetter = delegate;
        const bool finishShadow = shadowGlyph && ra == mesLo + 0x718u && (shadowEdge || GPR_U32(ctx, 6) == 4u);
        const uint32_t slot = finishShadow ? READ32(GPR_U32(ctx, 4) + 8u) + GPR_U32(ctx, 6) * 4u : 0u;
        static uint32_t lowFirst = 0;
        static unsigned lowFrame = ~0u;
        if (delegate && ra == mesLo + 0x448u && lowFrame != g_sorHudFrame)
            lowFrame = g_sorHudFrame, lowFirst = rec;
        const bool firstDone = lowFirst && ra == mesLo + 0x718u;
        const uint32_t lowSlot = firstDone ? READ32(GPR_U32(ctx, 4) + 8u) + GPR_U32(ctx, 6) * 4u : 0u;
        // SOR_LOW_LOG=1 (tests, 31/12/2026): every record of one frame in 120 while low letters are on the screen
        static const bool lowLog = [] { const char *e = std::getenv("SOR_LOW_LOG"); return e && *e == '1'; }();
        if (lowLog)
        {
            static unsigned seen = 0;
            if (delegate) seen = g_sorHudFrame;
            if (g_sorHudFrame % 120u == 0u && g_sorHudFrame - seen <= 2u)
                std::printf("[low] %u ra=%x slot=%x.%x rec=%x low=%d %08x %08x %08x %08x %08x %08x xy=%08x %08x\n", g_sorHudFrame, ra, GPR_U32(ctx, 4),
                            GPR_U32(ctx, 6), rec, (int)delegate, READ32(ADD32(rec, 4)), READ32(ADD32(rec, 8)), READ32(ADD32(rec, 12)),
                            READ32(ADD32(rec, 0x10)), READ32(ADD32(rec, 0x14)), READ32(ADD32(rec, 0x18)), READ32(ADD32(rec, 0x20)), READ32(ADD32(rec, 0x28)));
        }
        g_primEntry(rdram, ctx, rt);
        if (firstDone)
        {
            lowFirstLetter(rdram, ctx, rt, lowSlot, rec, lowFirst);
            lowFirst = 0;
        }
        if (finishShadow)
        {
            paperShadow(rdram, ctx, rt, slot, rec, shadowGlyph, shadowEdge);
            shadowGlyph = 0;
        }
        g_boxLetter = oldBox;
        g_dllLetter = previous;
    }
    PS2Runtime::RecompiledFunction g_storyImage = nullptr, g_mapEntry = nullptr, g_completeImage = nullptr;
    void storyImage(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        PS2Runtime *runtime = rt;
        // COMPLETE_DEMO's 512x480 disc picture (texture 0x4010) uses the same
        // 0x48-byte record and v1 end pointer as the briefing map, not a live grab.
        const bool complete = ctx->pc == SA(0x310B60u);
        const bool map = complete || ctx->pc == SA(0x335F60u);
        const auto draw = complete ? g_completeImage : map ? g_mapEntry : g_storyImage;
        if (map && ((complete ? !sorWidescreenOn() : !sorMenu43()) ||
                    (sorGpuDrawsWindow() && !sorGpuWideWindow()) ||
                    (!complete && hasWidePicture(BriefingArt)) || !READ32(kPacketCursor)))
        {
            draw(rdram, ctx, rt);
            return;
        }
        const uint32_t x = GPR_U32(ctx, 6) & 0xFFFFu, w = GPR_U32(ctx, 8) & 0xFFFFu, ra = GPR_U32(ctx, 31);
        const bool wide = map || (sorStory43() && x <= 16u && x + w * 16u >= 512u * 16u - 16u);
        const int sides = map ? 1 : sorTuning().storySides;
        if (wide && sides == 2 && !sorSuperwideOn())
        {   // its wide version from the 0-wide-21x9 / 0-wide-16x9 pack (mods/review/story_sides.py): left as wide as
            // the screen, as the title's background (no pack at 32:9: there the haze)
            g_sorPalBackdrop = true;
            g_storyImage(rdram, ctx, rt);
            g_sorPalBackdrop = false;
            return;
        }
        const R5900Context before = *ctx;
        const bool previous = g_briefingMap;
        // Enable the menu transform for this record only, never the question.
        const unsigned savedPalFrame = g_sorPalFrame;
        if (complete) g_sorPalFrame = g_sorHudFrame;
        g_briefingMap = map;
        draw(rdram, ctx, rt);
        g_briefingMap = previous;
        if (complete) g_sorPalFrame = savedPalFrame;
        if (!wide || ctx->pc != ra || sides == 0)
            return;
        const R5900Context after = *ctx;
        const uint32_t rec = GPR_U32(ctx, 3) - 0x48u;   // its last step: v1 = the record + 0x48
        const uint32_t xy0 = READ32(ADD32(rec, 0x20)), xy1 = READ32(ADD32(rec, 0x28)), xy2 = READ32(ADD32(rec, 0x38));
        const int32_t W = 512 * 16;
        const int32_t lo = (int32_t)(xy0 & 0xFFFFu) - 0x7000, hi = (int32_t)(xy1 & 0xFFFFu) - 0x7000;   // squeezed
        if (lo < 16 || hi > W - 16)
            return;
        // The end-of-level picture is letterboxed (rows 5.5..175.9 of 224, measured on the American first match): its
        // sides keep the same black bars, and the haze comes from the middle of the part between them.
        const uint32_t top = (xy0 & 0xFFFF0000u) + (complete ? 88u << 16 : 0u),
                       bottom = complete ? (xy0 & 0xFFFF0000u) + (2814u << 16) : xy2 & 0xFFFF0000u, vBottom = READ32(ADD32(rec, 0x30)) & 0xFFFF0000u;
        const int32_t U = (int32_t)(READ32(ADD32(rec, 0x1C)) & 0xFFFFu);   // the right edge's texel (x16)
        const uint32_t colour = READ32(ADD32(rec, 8));
        // The sides: the dark wood around the parchment (its outer 16 pixels, about 26-32 of 255 on the author's photo of
        // 26/11 12:31; then a darker line and the torn edge, which 60 pixels mirrored onto the sides at 13:39) as a soft
        // haze. The whole height of those 16 pixels, stretched, made long streaks (16:27, the author: «la sfumatura fa
        // cagare»): only 4 of their rows, about the middle, so every band is that small patch enlarged many times and
        // smooth; 24 bands, fading straight to black.
        const int32_t d = std::min(U, 16 * 16);
        const int N = 24;
        if (map)
        {
            const uint32_t next = READ32(kPacketCursor), end = READ32(kPacketCursor + 4u);
            if (!next || next > end || end - next < 2u * N * 0x48u)
                return;
        }
        const uint32_t vMid = (vBottom >> 16) * (complete ? 81u : 100u) / 200u, vA = (vMid - 32u) << 16, vB = (vMid + 32u) << 16;
        for (int side = 0; side < 2; side++)
            for (int j = 0; j < N; j++)
            {
                int32_t xa, xb, ua, ub;   // the band's left and right on screen, and the texels there
                if (side == 0)
                    xa = lo - lo * (j + 1) / N, xb = lo - lo * j / N, ua = d * (j + 1) / N, ub = d * j / N;
                else
                    xa = hi + (W - hi) * j / N, xb = hi + (W - hi) * (j + 1) / N, ua = U - d * j / N, ub = U - d * (j + 1) / N;
                const float f = (j + 0.5f) / N, b = 1.0f - f;
                uint32_t dark = colour & 0xFF000000u;
                for (int s = 0; s < 24; s += 8)
                    dark |= (uint32_t)((float)((colour >> s) & 0xFFu) * b) << s;
                const uint32_t XA = (uint32_t)(xa + 0x7000) & 0xFFFFu, XB = (uint32_t)(xb + 0x7000) & 0xFFFFu;
                // one band: a record of the game's own (it takes one and links it), then its corners, texels, colour
                auto band = [&](uint32_t col, uint32_t v0, uint32_t v1) {
                    *ctx = before;
                    draw(rdram, ctx, rt);
                    if (ctx->pc != ra)   // stopped half-way: that record was never linked, nothing to undo
                        return false;
                    const uint32_t r = GPR_U32(ctx, 3) - 0x48u;
                    WRITE32(ADD32(r, 8), col);
                    WRITE32(ADD32(r, 0x18), v0 | ((uint32_t)ua & 0xFFFFu));
                    WRITE32(ADD32(r, 0x1C), v0 | ((uint32_t)ub & 0xFFFFu));
                    WRITE32(ADD32(r, 0x30), v1 | ((uint32_t)ua & 0xFFFFu));
                    WRITE32(ADD32(r, 0x34), v1 | ((uint32_t)ub & 0xFFFFu));
                    WRITE32(ADD32(r, 0x20), top | XA);
                    WRITE32(ADD32(r, 0x28), top | XB);
                    WRITE32(ADD32(r, 0x38), bottom | XA);
                    WRITE32(ADD32(r, 0x40), bottom | XB);
                    return true;
                };
                // (17:41: the real wood near the picture, faded by alpha, was cut off at the 7th band: the GS drops
                // pixels under about 0x30 of alpha. The haze stays alone; the picture mode is the real fix.)
                // Briefing only: mirror the join, then contract to the central
                // four rows within the first few bands. No extra records.
                const uint32_t extra = map && !complete && j < 5 && vMid > 32u ? ((vMid - 32u) * (5-j) * (5-j) / 25u) << 16 : 0u;
                if (!band(dark, vA - extra, vB + extra))
                    break;
            }
        *ctx = after;
    }
    // The load / save page's picture (classSAVELOAD::disp_sub, one rectangle a call) without the wide pictures' pack: 4:3
    // like its words and lines, with the haze of the story page at the sides (24/12: it was stretched, its frame wider
    // than the rows in it). Each band is one more call of the game's function, its record rewritten in primEntry.
    void loadSub(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        PS2Runtime *runtime = rt;
        if (ctx->pc != SA(0x33CA60u) || g_loadPage || !sorMenu43() || (sorGpuDrawsWindow() && !sorGpuWideWindow()) ||
            hasWidePicture(SubMenuArt))
        {
            g_loadSub(rdram, ctx, rt);
            return;
        }
        const R5900Context before = *ctx;
        const uint32_t ra = GPR_U32(ctx, 31);
        const bool oldPicture = g_menuPicture;
        g_loadPage = g_menuPicture = true;
        g_loadWide = false;
        g_picWatch = true;
        g_loadSub(rdram, ctx, rt);
        g_picWatch = false;
        g_menuPicture = oldPicture;
        if (g_loadWide && ctx->pc == ra && g_picTable)
        {
            pictureSides(rdram, ctx, rt, 11);
            g_loadWide = false;
        }
        const int N = 24;
        const uint32_t next = READ32(kPacketCursor), end = READ32(kPacketCursor + 4u);
        if (g_loadWide && ctx->pc == ra && next && next <= end && end - next >= 2u * N * 0x40u)
        {
            const R5900Context after = *ctx;
            const uint32_t colour = g_loadRec[0], t0 = g_loadRec[1], t1 = g_loadRec[2], y = g_loadRec[3] & 0xFFFF0000u,
                           height = g_loadRec[4] & 0xFFFF0000u;
            const int32_t u0 = (int32_t)(t0 & 65535u), u1 = (int32_t)(t1 & 65535u), W = 512 * 16;
            const int32_t v0 = (int32_t)(t0 >> 16), v1 = (int32_t)(t1 >> 16), mid = (v0 + v1) / 2;
            const uint32_t va = (uint32_t)std::max(v0, mid - 32) << 16, vb = (uint32_t)std::min(v1, mid + 32) << 16;
            const float k = sorSuperwideOn() ? 8.0f / 3.0f : sorUltrawideOn() ? 16.0f / 9.0f : 4.0f / 3.0f;
            const int32_t L = W / 2 - (int32_t)((float)(W / 2) / k), d = std::min(u1 - u0, 16 * 16);
            const bool oldBackdrop = g_sorPalBackdrop;
            g_loadBand = g_sorPalBackdrop = true;
            for (int j = 0; j < 2 * N && d > 0; j++)
            {
                const int i = j % N, a = L * i / N, b = L * (i + 1) / N, ta = d * i / N, tb = d * (i + 1) / N;
                const bool right = j >= N;
                const float f = 0.7f * (1.0f - (i + 0.5f) / N);
                uint32_t dark = colour & 0xFF000000u;
                for (int s = 0; s < 24; s += 8)
                    dark |= (uint32_t)((float)((colour >> s) & 0xFFu) * f) << s;
                g_loadRec[0] = dark;
                g_loadRec[1] = va | (uint32_t)(right ? u1 - ta : u0 + tb);   // mirrored, going out from the join
                g_loadRec[2] = vb | (uint32_t)(right ? u1 - tb : u0 + ta);
                g_loadRec[3] = y | (uint32_t)(0x7000 + (right ? W - L + a : L - b));
                g_loadRec[4] = height | (uint32_t)(b - a);
                *ctx = before;
                g_loadSub(rdram, ctx, rt);
                if (ctx->pc != ra)
                    break;
            }
            g_loadBand = false;
            g_sorPalBackdrop = oldBackdrop;
            *ctx = after;
        }
        g_loadPage = false;
    }
    void sprTrans(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        PS2Runtime *rt = runtime;
        // the story page's X and O buttons (its only sprites on the bottom line, x 344..399 of 512) moved by
        // story_buttons_x of sor-tuning.ini: before the squeeze, so 16 = one page pixel
        static bool storyButtonInner = false;
        const int32_t bdx = sorTuning().storyButtonsX;
        if (bdx && sorStoryOn() && !g_sorPalBackdrop && !storyButtonInner)
        {
            const int32_t bx = (int32_t)GPR_U32(ctx, 7), by = (int32_t)GPR_U32(ctx, 8);
            if (bx >= 5000 && bx <= 6600 && by >= 2900 && by <= 3500)
            {
                const uint32_t s = GPR_U32(ctx, 29), k8 = READ32(ADD32(s, 8)), k32 = READ32(ADD32(s, 32));
                const uint32_t d = (uint32_t)(bdx * 16);
                SET_GPR_U32(ctx, 7, (uint32_t)bx + d);
                SET_GPR_U32(ctx, 10, GPR_U32(ctx, 10) + d);
                WRITE32(ADD32(s, 8), k8 + d);
                WRITE32(ADD32(s, 32), k32 + d);
                storyButtonInner = true;
                sprTrans(rdram, ctx, runtime);
                storyButtonInner = false;
                WRITE32(ADD32(s, 8), k8);
                WRITE32(ADD32(s, 32), k32);
                return;
            }
        }
        if (ctx->pc != kSprTrans || g_sorPalBackdrop || !sorPalselectOn() || !sorWidescreenOn())
        {
            g_sprTrans(rdram, ctx, rt);
            return;
        }
        const uint32_t sp = GPR_U32(ctx, 29);
        int32_t x[4] = {(int32_t)GPR_U32(ctx, 7), (int32_t)GPR_U32(ctx, 10),
                        (int32_t)READ32(ADD32(sp, 8)), (int32_t)READ32(ADD32(sp, 32))};
        int32_t lo = x[0], hi = x[0];
        for (int i = 0; i < 4; i++) { lo = x[i] < lo ? x[i] : lo; hi = x[i] > hi ? x[i] : hi; }
        static const uint32_t mapLo = SA(0x2FC500u), mapHi = SA(0x2FD610u);   // the map: its parchment 4:3 too (21/11)
        const bool mapPage = g_jumpMap || g_inMenu == mapLo || (g_sorHudSite >= mapLo && g_sorHudSite < mapHi);
        const bool story = sorStoryOn();
        static const bool off = [] { const char *e = std::getenv("SOR_MENU43_BACKDROP"); return e && *e == '0'; }();
        // Mini games, cheats and load / save: without the wide pictures' pack (a new player) their 4:3 picture was
        // stretched, title and words painted in it included, under the squeezed letters (24/12).
        constexpr uint32_t galleryList = SA(0x3FA0B0u) + (0x3FA85Cu - 0x3FA0B0u);   // ART GALLERY's parchment: its site, g_inMenu is not set there
        const bool subMenu = (g_sorHudSite == galleryList || g_inMenu == SA(0x3F8960u) || g_inMenu == SA(0x3F9440u) || g_inMenu == SA(0x33CE40u)) &&
                             !hasWidePicture(SubMenuArt);
        const bool picture = !mapPage && !off && (!sorGpuDrawsWindow() || sorGpuWideWindow()) && lo >= -16 && lo <= 16 && hi >= 511 * 16 && hi <= 513 * 16 &&
            ((g_sorHudSite == SA(0x13DF3Cu) && !hasWidePicture(TitleArt)) ||
             (g_sorHudSite == SA(0x3FB6BCu) && !hasWidePicture(SecretsArt)) || g_sorHudSite == gallerySite || subMenu || g_inMenu == SA(0x2F6210u));
        // The results after a round (classRESULT_TASK::salvo_paper_entry, result_img_entry): each parchment is a picture as wide as the screen,
        // not a background: 4:3 with its words, black sides (30/12/2026, the author: «quelle pergamene sono stirate»).
        const bool results = g_sorHudSite >= SA(0x3DB080u) && g_sorHudSite < SA(0x3DB180u) + 0x540u;   // the site: g_inMenu is the outer function
        if (hi - lo >= 512 * 16 * 9 / 10 && !mapPage && !story && !picture && !results)
        {   // the background: left as wide as the screen; its picture is a 21:9 one in the menus-hd pack (the
            // original 4:3 in the middle, the sides faded to black: mods/review/wide_background.py)
            g_sorPalBackdrop = true;
            g_sprTrans(rdram, ctx, rt);
            g_sorPalBackdrop = false;
            return;
        }
        const bool flat = picture;
        if (flat)
            ;   // the same sides as SALVOS, below
        else if (mapPage)
            ;   // centred, no edge fill
        else if (sidePage(g_inMenu))
            ;   // its sides: pageSides, once the page is drawn
        else if (story)                       // the story parchment's too
            sorSideFill(rdram, ctx, runtime, x, lo, hi, false);
        const bool previous = g_menuPicture;
        g_menuPicture = picture || results;
        g_picWatch = flat;
        g_sprTrans(rdram, ctx, rt);
        g_picWatch = false;
        g_menuPicture = previous;
        if (flat)
            pictureSides(rdram, ctx, rt, g_sorHudSite == gallerySite ? 36 : 11);
    }
}
// The hit lines alone, without the dot, in the middle of the screen (1/1/2027, pc/sor_attori.cpp freeHit). The game's own
// call for the lock-on marker, four times at the same point, gives the four records sorMarkerEnd draws over.
void sorMarkerBegin();
void sorMarkerEnd(uint8_t *, R5900Context *, PS2Runtime *, uint32_t, bool);
void sorMarkerCentre(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt, uint32_t colour)
{
    PS2Runtime *runtime = rt;
    static const uint32_t address = SA(0x334C00u); // classANM_SPR::spr_gp_disp
    static const auto sprite = rt->lookupFunction(address);
    if (!sprite || sorMenuPageOn())
        return;
    sorMarkerBegin();
    if (markerCount < 0)
        return;
    const R5900Context before = *ctx;
    const uint32_t sp = GPR_U32(ctx, 29) - 0x40u;
    for (uint32_t turn : {0x600u, 0xA00u, 0x200u, 0xE00u})
    {
        *ctx = before;
        SET_GPR_U32(ctx, 29, sp);
        for (uint32_t i : {0u, 8u}) // its size
        {
            WRITE32(sp + i, 0x80u);
            WRITE32(sp + i + 4u, 0u);
        }
        WRITE32(sp + 16u, turn);
        WRITE32(sp + 20u, 0u);
        SET_GPR_U32(ctx, 4, SA(0x4FFB00u)); // Anm_spr
        SET_GPR_U32(ctx, 5, 0x91u);
        SET_GPR_U32(ctx, 6, 0x14u);
        SET_GPR_U32(ctx, 7, 256u * 16u);      // the middle: 512 x 224 lines
        SET_GPR_U32(ctx, 8, 2u * 112u * 16u);
        SET_GPR_U32(ctx, 9, 0x00FFFFF8u);
        SET_GPR_U32(ctx, 10, 2u);
        SET_GPR_S32(ctx, 11, (int32_t)0x807F7F7Fu);
        ctx->pc = address;
        sprite(rdram, ctx, rt);
    }
    *ctx = before;
    sorMarkerEnd(rdram, ctx, rt, colour, false);
}
// The four rotated sprites in Lock_on_cursor_disp share a centre. Use their actual screen
// coordinates after projection, not the current HUD texture, palette or renderer batch.
void sorMarkerBegin()
{
    static const bool enabled = !std::getenv("SORGS_LOCKON") || *std::getenv("SORGS_LOCKON") != '0';
    markerCount = enabled ? 0 : -1;
}
void sorMarkerEnd(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime, uint32_t colour, bool dot)
{
    const int count = markerCount;
    markerCount = -1;
    if (count < 0) return;
    static int last = -1;
    if (last != count && count != 0)
    {
        std::printf("[sor] lock-on: %d sprite records, %s\n", count, count == 4 ? "arena contours" : "original draw");
        last = count;
    }
    if (count != 4) return;
    int cx = 0, cy = 0;
    for (uint32_t rec : markerRecords)
        for (uint32_t offset : {32u, 40u, 56u, 64u})
        {
            uint32_t xy = READ32(rec + offset);
            cx += xy & 65535u;
            cy += xy >> 16;
        }
    cx = (cx + 8) / 16;
    cy = (cy + 8) / 16;
    // GSState applies its square AFTER HUD scaling. Do not squeeze a second time on wide screens.
    // The original UV inset of 1/4 texel on either side samples 62 of the 64 HD pixels.
    auto point = [&](float x, float y) {
        return (uint32_t)std::clamp(cx + (int)std::lround(x), 0, 65535) |
               ((uint32_t)std::clamp(cy + (int)std::lround(y), 0, 65535) << 16);
    };
    const uint32_t z = READ32(markerRecords[0] + 36u);
    const R5900Context before = *ctx;
    static unsigned turn = 0;
    uint32_t next = kMarkerBase + (turn++ % 3u) * kMarkerBlock;
    unsigned used = 0;
    // The list is drawn backwards. Submit the bright centre first, then its soft rim and black keyline.
    auto strip = [&](uint32_t rgb, unsigned alpha, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
        const bool extra = used >= 4;
        const uint32_t rec = extra ? next : markerRecords[used];
        ++used;
        WRITE32(rec + 4u, 0x34200244u | 0x32000u);
        WRITE32(rec + 8u, 0x80000000u | ((rgb & 255u) << 16) | (rgb & 0xFF00u) | ((rgb >> 16) & 255u));
        WRITE32(rec + 12u, alpha << 24);
        uint32_t pos = rec + 16u;
        for (uint32_t xy : {a,b,c,d}) {
            WRITE32(pos, xy);
            WRITE32(pos + 4u, z);
            pos += 8u;
        }
        if (!extra) return;
        *ctx = before;
        SET_GPR_U32(ctx, 4, markerTable);
        SET_GPR_U32(ctx, 5, rec);
        SET_GPR_U32(ctx, 6, markerSlot);
        ctx->pc = SA(0x1378E0u);
        const bool oldBackdrop = g_sorPalBackdrop;
        g_sorPalBackdrop = true; // already projected, even as the pause menu closes
        g_primEntry(rdram, ctx, runtime);
        g_sorPalBackdrop = oldBackdrop;
        next += 48u;
    };
    // Contours measured on lockon-cells.png: core radius 20, outline radius 24.
    // Two opacity steps straddle each edge; no dependency on the current area's palette.
    constexpr float y[] = {-1,-.92388f,-.707107f,-.382683f,0,.382683f,.707107f,.92388f,1};
    constexpr float w[] = {0,.382683f,.707107f,.92388f,1,.92388f,.707107f,.382683f,0};
    const bool kill = colour & (1u << 25);
    const int killTime = kill ? (int)std::min(27u, colour >> 26) : 0;
    const float scale = (54 + killTime * 42 / 27) / 31.f;
    for (int layer = 0; layer < 4; ++layer)
    {
        const bool black = layer >= 2;
        const unsigned alpha = (layer & 1) ? 64u : 128u;
        const float edge = (layer & 1) ? .55f : -.55f;
        const float r = (black ? 24.f : 20.f) * 20.f / 31.f + edge;
        for (int i = 0; dot && i < 8; ++i)
            strip(black ? 0u : colour, alpha, point(-r*w[i],r*y[i]), point(r*w[i],r*y[i]),
                  point(-r*w[i+1],r*y[i+1]), point(r*w[i+1],r*y[i+1]));
        if (!(colour & (1u << 24))) continue;
        // In the diagonal basis ((x+y)/2, (x-y)/2), measured in the same HD pixels.
        const float feather = edge * .65f * scale;
        const float a = (black ? 8.45f : 10.2f) * scale - feather;
        const float b = (black ? 21.45f : 19.8f) * scale + feather;
        const float h = (black ? 4.35f : 2.7f) * scale + feather;
        for (int dx : {-1,1}) for (int dy : {-1,1})
            strip(black ? 0u : kill ? 0xFF2020u : 0xFFFFFFu, alpha,
                  point(dx*(a-h),dy*(a+h)), point(dx*(a+h),dy*(a-h)),
                  point(dx*(b-h),dy*(b+h)), point(dx*(b+h),dy*(b-h)));
    }
    *ctx = before;
}
void sorPalselectInstalla(PS2Runtime &rt)
{
    g_sprTrans = rt.lookupFunction(kSprTrans);
    if (!g_sprTrans)
        return;
    rt.registerFunction(kSprTrans, sprTrans);
    if ((originalButton = rt.lookupFunction(SA(0x216150u))))
        rt.registerFunction(SA(0x216150u), inlineButton);
    for (int i = 0; i < 3; i++)
        if (kLifeGauge[i] && (g_lifeGauge[i] = rt.lookupFunction(kLifeGauge[i])))
            rt.registerFunction(kLifeGauge[i], lifeGauge);
    if (kPalTrans && (g_palTrans = rt.lookupFunction(kPalTrans)))
        rt.registerFunction(kPalTrans, palTrans);
    for (size_t i = 0; i < sizeof(kMenus43) / sizeof(kMenus43[0]); i++)
        if ((g_menus43[i] = rt.lookupFunction(kMenus43[i])))
            rt.registerFunction(kMenus43[i], menu43);
    if ((g_storyImage = rt.lookupFunction(SA(0x347F80u))))   // classSTORY_TASK::image_entry: the page's sides
        rt.registerFunction(SA(0x347F80u), storyImage);
    if ((g_mapEntry = rt.lookupFunction(SA(0x335F60u))))
        rt.registerFunction(SA(0x335F60u), storyImage);
    if ((g_completeImage = rt.lookupFunction(SA(0x310B60u))))
        rt.registerFunction(SA(0x310B60u), storyImage);
    if ((g_centering = rt.lookupFunction(SA(0x215120u) - 0x1570u)))   // 0x213BB0, the American 0x213780
        rt.registerFunction(SA(0x215120u) - 0x1570u, centering);
    if ((g_messPrint = rt.lookupFunction(SA(0x2183D0u))))
        rt.registerFunction(SA(0x2183D0u), messPrint);
    if ((g_shopTrans = rt.lookupFunction(SA(0x30AC00u))))
        rt.registerFunction(SA(0x30AC00u), shopTrans);
    if ((g_iconDraw = rt.lookupFunction(SA(0x204DC0u))))
        rt.registerFunction(SA(0x204DC0u), iconDraw);
    if ((g_loadSub = rt.lookupFunction(SA(0x33CA60u))))
        rt.registerFunction(SA(0x33CA60u), loadSub);
    if ((g_spriteGroup = rt.lookupFunction(SA(0x334C00u))))
        rt.registerFunction(SA(0x334C00u), spriteGroup);
    if ((g_primEntry = rt.lookupFunction(SA(0x1378E0u))))   // the story page's "/ NEXT" (primEntry)
        rt.registerFunction(SA(0x1378E0u), primEntry);
    std::printf("[sor] language screen: 4:3 in the middle on a wide screen\n");
    std::fflush(stdout);
}
bool sorHudSqueezeAt(uint32_t site, int32_t *x)
{
    // This entry point serves gameplay as well as menus. The backdrop flag
    // would only suppress menu transforms, leaving combat text squeezed twice.
    if (g_dllLetter && site == SA(0x215120u))
        return false;
    const uint32_t o = g_sorHudSite;
    g_sorHudSite = site;
    const bool r = sorHudSqueeze(x);
    g_sorHudSite = o;
    return r;
}
bool sorHudSqueezeBriefing14(uint32_t site, int32_t *x)
{
    return (site == (0x80000000u | SA(0x33601Cu)) || site == (0x80000000u | SA(0x310C18u))) &&
           sorHudSqueezeAt(site, x);
}
static bool sorHudGameplay()
{
    static unsigned lastCount = 0;
    static auto lastSeen = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    const unsigned c = g_sorWideCamera.load(std::memory_order_relaxed) + g_sorLifeGauge.load(std::memory_order_relaxed);
    // The clock alone is not enough: after a hitch longer than 250 ms the first picture whose panels come before its camera
    // was taken for a menu and "Basement"'s parchment went as wide as at 4:3 for one frame (31/12/2026). Two game frames count too.
    static unsigned seenFrame = 0;
    if (c != lastCount) { lastCount = c; lastSeen = now; seenFrame = g_sorHudFrame; }
    // a film on (MPEG.cpp): never the game, even if the life bar's functions run under it (21/11, the author: the
    // films' START / SKIP showed twice, one copy squeezed)
    static unsigned lastFilm = 0;
    static auto filmSeen = std::chrono::steady_clock::time_point{};
    const unsigned f = g_sorFilmFourThree.load(std::memory_order_relaxed);
    if (f != lastFilm) { lastFilm = f; filmSeen = now; }
    if (now - filmSeen < std::chrono::milliseconds(250))
        return false;
    return now - lastSeen < std::chrono::milliseconds(250) || (lastCount && g_sorHudFrame - seenFrame <= 2u);
}
bool sorHudSqueezeImpl(int32_t *x);
bool sorHudSqueeze(int32_t *x)
{
    return sorHudSqueezeImpl(x);
}
bool sorHudSqueezeImpl(int32_t *x)
{
    // SOR_SITE_LOG=1 (tests): every site that comes to be squeezed, in sor_site.log, when first seen and again after
    // 2 s away, with the time, whether it counts as play and its x span: to find what draws NOW LOADING
    {
        static const bool on = [] { const char *e = std::getenv("SOR_SITE_LOG"); return e && e[0] == '1'; }();
        if (on)
        {
            static FILE *f = std::fopen("sor_site.log", "w");
            static const auto t0 = std::chrono::steady_clock::now();
            static std::unordered_map<uint32_t, std::chrono::steady_clock::time_point> last;
            const auto now = std::chrono::steady_clock::now();
            auto it = last.find(g_sorHudSite);
            const bool show = it == last.end() || now - it->second > std::chrono::seconds(2);
            last[g_sorHudSite] = now;
            if (show && f)
            {
                int32_t lo = x[0], hi = x[0];
                for (int i = 0; i < 4; i++) { lo = x[i] < lo ? x[i] : lo; hi = x[i] > hi ? x[i] : hi; }
                std::fprintf(f, "t=%8.2f site=%08x play=%d pal=%d x=%d..%d\n",
                             std::chrono::duration<double>(now - t0).count(), g_sorHudSite, (int)sorHudGameplay(),
                             (int)sorPalselectOn(), lo / 16, hi / 16);
                std::fflush(f);
            }
        }
    }
    static const bool off = [] { const char *e = std::getenv("SOR_HUD_STRETCH"); return e && e[0] == '1'; }();
    if (off || !sorWidescreenOn())
        return false;
    if (sorPalselectOn())
    {   // the language screen: everything 4:3 in the middle, the background stays wide (a 21:9 picture)
        if (g_sorPalBackdrop)
            return false;
        const int32_t W = 512 * 16;   // this screen is 512 pixels wide (its background: 0..8192)
        {   // as wide as the screen (a background or a fade, from the draw list): left wide
            int32_t lo = x[0], hi = x[0];
            for (int i = 0; i < 4; i++) { lo = x[i] < lo ? x[i] : lo; hi = x[i] > hi ? x[i] : hi; }
            // the map (classMAP::trans, 0x2FC500..0x2FD610): its parchment too, or the men and the doors are
            // no longer on their places (21/11, the author: «la mappa... va anche strecciata con anche tutti gli omini»)
            static const uint32_t mapLo = SA(0x2FC500u), mapHi = SA(0x2FD610u);
            const bool map = g_jumpMap || g_inMenu == mapLo || (g_sorHudSite >= mapLo && g_sorHudSite < mapHi);
            if (hi - lo >= W * 9 / 10 && !map && !sorStoryOn() && !g_menuPicture && !g_briefingMap)
                return false;
        }
        const float k = sorSuperwideOn() ? 8.0f / 3.0f : sorUltrawideOn() ? 16.0f / 9.0f : 4.0f / 3.0f;
        for (int i = 0; i < 4; i++)
            x[i] = W / 2 + (int32_t)((float)(x[i] - W / 2) / k);
        return true;
    }
    if (g_sorHudSite == 1 && g_iconFrame && g_iconRam)
    {
        const int32_t a = (int32_t)(*(const uint32_t *)(g_iconRam + ((g_iconFrame + 0xB0u) & PS2_RAM_MASK))) - 0x7000;
        for (int i = 0; i < 4; i++)
            x[i] = a + (int32_t)((float)(x[i] - a) / sorWideK());
        return true;
    }
    if (g_sorHudSite <= 1)
        return false;
    // x: the four corners' x, in 1/16 pixel (read and written back by the translated code)
    int32_t lo = x[0], hi = x[0];
    for (int i = 0; i < 4; i++) { const int32_t v = x[i]; lo = v < lo ? v : lo; hi = v > hi ? v : hi; }
    const int32_t W = 640 * 16;
    // 25/11/2026: while playing, the game's picture is 512 pixels wide (GS x 0..8192, measured on the crowd gauge),
    // not 640, so the pieces go toward its centre, 256, or its right edge, 512: toward 320 the explanations'
    // parchment sat about 28 game pixels right of the middle at 21:9 (16 at 16:9). Which third a site is in is still
    // read on 640 (213 / 427), so every piece keeps the side already checked (the circle inside the text stays with
    // the parchment), and so is the screen-wide test below (the parchment spans about 478 of the 512).
    const int32_t F = 512 * 16;
    const float k = sorSuperwideOn() ? 8.0f / 3.0f : sorUltrawideOn() ? 16.0f / 9.0f : 4.0f / 3.0f;
    // A choice cursor and its rectangle belong to the message, even when
    // the camera has stopped (the question after a level).
    const bool choice = g_sorHudSite == SA(0x21607Cu) || g_sorHudSite == SA(0x215BE0u);
    if (choice)
    {
        choiceFrame = g_sorHudFrame;
        wideEvent("Message choice", "centred cursor, highlight and text");
    }
    // queue_move emits the selected cursor first, then its lines in the same frame.
    const bool choiceText = choiceFrame == g_sorHudFrame && g_sorHudSite == SA(0x215120u);
    // queue_move draws the two parchment layers AFTER the text. A stationary
    // dialogue can outlive the camera heartbeat; do not mark the entire frame.
    constexpr uint32_t pen = SA(0x215120u);
    const bool dialogue = (g_boxLetter && g_sorHudSite == pen) ||
        ((boxButton || g_sorHudSite == pen + (0x218200u - 0x215120u) ||
          g_sorHudSite == pen + (0x218240u - 0x215120u)) && (!sorGpuDrawsWindow() || sorGpuWideWindow()));
    if (!choice && !choiceText && !sorHudGameplay() && !dialogue)
        return false;   // menus and the game's scenes stay wide, as before (the author, 20/11: «a me non piace che diventa 4/3»)
    if (hi - lo >= W * 9 / 10)
        return false;   // as wide as the screen: a fade or a background
    // where this site's pictures were in the last frame (sorHudFrame, once a frame)
    struct Span { int32_t lo, hi, lastLo, lastHi; unsigned frame; };
    static std::unordered_map<uint32_t, Span> spans;
    const unsigned frame = g_sorHudFrame;
    auto it = spans.find(g_sorHudSite);
    if (it == spans.end())
        it = spans.emplace(g_sorHudSite, Span{lo, hi, lo, hi, frame}).first;
    Span &s = it->second;
    if (s.frame != frame) { s.lastLo = s.lo; s.lastHi = s.hi; s.lo = lo; s.hi = hi; s.frame = frame; }
    else { s.lo = lo < s.lo ? lo : s.lo; s.hi = hi > s.hi ? hi : s.hi; }
    const int32_t mid = (s.lastLo + s.lastHi) / 2;
    int32_t anchor = mid < W / 3 ? 0 : mid > W * 2 / 3 ? F : F / 2;
    // Colosseum_Ext_Cockpit: the required-points row (y = 0x1960, or 0x19A0 below the kills) uses separate calls
    // for the label and each digit. Keep even the last digits of long translations on the left.
    // The two discs have different branches here, not a constant address offset.
#if defined(SOR_REGION_USA)
    constexpr uint32_t pointsFirst = 0x1FE830u, pointsLast = 0x1FED84u;
    constexpr uint32_t altLabel = 0x1FF41Cu, belowFirst = 0x1FF688u, belowLast = 0x1FFBC8u;
#else
    constexpr uint32_t pointsFirst = 0x1FE9FCu, pointsLast = 0x1FEF54u;
    constexpr uint32_t altLabel = 0x1FF62Cu, belowFirst = 0x1FF898u, belowLast = 0x1FFDD8u;
#endif
    if ((g_sorHudSite >= pointsFirst && g_sorHudSite <= pointsLast) || g_sorHudSite == altLabel ||
        (g_sorHudSite >= belowFirst && g_sorHudSite <= belowLast))
        anchor = 0;
    // The player's gauge (entry00_life_gauge). In the chariot race the same function also draws the course and the laps on
    // the right (from x 324): the middle of it all was the screen's, so the frame went there, away from the weapon and its
    // yellow bar (31/12/2026, the author's picture). Each piece to its own side; the frame ends before x 280.
    if (g_sorHudSite == SA(0x20F400u))
        anchor = lo >= 300 * 16 ? F : 0;
    // the talks' parchment and letters (classMESSAGE, 0x2133F0..0x219580) always about the middle: the letters come
    // one by one, so their span starts on the left and they went to the left edge (21/11, the author: «il riquadro
    // ... non e centrato... le scritte sono diventate trasparenti»)
    static const uint32_t mesLo = SA(0x2133F0u), mesHi = SA(0x219580u);
    static const uint32_t btnLo = SA(0x216150u), btnHi = SA(0x216290u);   // button_disp (START / SKIP): as before
    const bool button = g_sorHudSite >= btnLo && g_sorHudSite < btnHi;
    if (g_sorHudSite >= mesLo && g_sorHudSite < mesHi && !button)
        anchor = F / 2;
    // a button inside the text (the tutorial's circle in «Press the O button») goes with the parchment, about the
    // middle; START / SKIP in the right corner stay on the right. Its own quad decides: one site draws all the buttons
    // of a frame (24/11/2026, the author: «il cerchio che e spostato dove c'e il riquadro di spiegazione»)
    if (button)
        anchor = !g_inlineButton && g_sorHudFrame - g_shopFrame > 2u && (lo + hi) / 2 > W * 2 / 3 ? F : F / 2;
    // the crowd's horn gauge (classCOCKPIT::level_disp_trans: frame, fill, the thin salvo chain timer under it, TOTAL
    // and the number; with the salvo words it draws through entry_new_salvo_name: 0x2064F0..0x208AC0) to the right
    // edge, as the life bar to the left; only what lies in the left third (salvo words coming in from the left) keeps
    // its place (24/11/2026, the author: «a bordo dello schermo a destra... come abbiamo fatto per la vita a sinistra»)
    // 25/11/2026, measured (sor_hud_crowd.log against the author's two pictures, and the shift between anchors 640 and
    // 576): while playing, the game's picture is 512 pixels wide, its right edge at x 512, not 640 (anchored at 640 the
    // gauge went past it: «si deve agganciare al bordo in base alla risoluzione»). Anchored at 512 every piece keeps its
    // own distance from the edge, shrunk like the picture, on any screen (the horn's end, x 503, is 9 pixels from the
    // edge in the game). classCOCKPIT::move draws pieces on the right too (EU 0x20D160, USA 0x20CD30): those anchored
    // right go with them, as every piece anchored right (F).
    static const uint32_t crowdLo = SA(0x2064F0u), crowdHi = SA(0x208AC0u);
    if (g_sorHudSite >= crowdLo && g_sorHudSite < crowdHi && mid >= W / 3)
        anchor = F;
    static bool said = false;   // once, in the run log: the build he plays squeezes on the 512-px picture
    if (!said)
    {
        said = true;
        std::printf("[sor] HUD in play: squeezed on the 512-px picture (centre 256, right edge 512)\n");
    }
    for (int i = 0; i < 4; i++)
        x[i] = anchor + (int32_t)((float)(x[i] - anchor) / k);
    return true;
}

// 60 Hz (SOR_60HZ, from the launcher): the game's video mode byte to start with, 0 = leave it to the game.
int sorVideoMode()
{
    static const int m = [] { const char *e = std::getenv("SOR_60HZ"); return e ? std::atoi(e) : 0; }();
    return m;
}

// Interlacing as on the PS2 (SOR_INTERLACE=1); off by default: the picture no longer shakes half a line.
bool sorInterlaceOn()
{
    static const bool on = [] { const char *e = std::getenv("SOR_INTERLACE"); return e && e[0] == '1'; }();
    return on;
}

namespace
{
    std::atomic<PS2Runtime *> g_runtime{nullptr};

    const char *statoThread(EeThreadStatus s)
    {
        switch (s)
        {
        case EeThreadStatus::Running: return "in corsa";
        case EeThreadStatus::Ready: return "pronto";
        case EeThreadStatus::Waiting: return "in attesa";
        case EeThreadStatus::WaitingSuspended: return "in attesa+sospeso";
        case EeThreadStatus::Suspended: return "sospeso";
        case EeThreadStatus::Dormant: return "dormiente";
        }
        return "?";
    }

    const char *motivoAttesa(EeWaitReason w)
    {
        switch (w)
        {
        case EeWaitReason::None: return "-";
        case EeWaitReason::Sleep: return "sleep";
        case EeWaitReason::Semaphore: return "semaforo";
        case EeWaitReason::EventFlag: return "eventflag";
        case EeWaitReason::VSync: return "vsync";
        case EeWaitReason::External: return "esterno";
        case EeWaitReason::Mpeg: return "mpeg";
        }
        return "?";
    }

    // Rapporto sullo stato: thread del gioco (EE) e processore IOP.
    void rapporto(int t)
    {
        PS2Runtime *rt = g_runtime.load();
        if (!rt)
            return;
        const EeKernelSnapshot ee = rt->eeScheduler().snapshot();
        std::printf("\n[sor] === stato a %d s: ciclo EE %llu, thread in corsa %d ===\n", t,
                    (unsigned long long)ee.eeCycle, ee.runningThreadId);
        for (const auto &th : ee.threads)
            std::printf("[sor] thread %d: %s, attesa %s %d, pc=0x%x ra=0x%x entry=0x%x prio=%d\n", th.id,
                        statoThread(th.status), motivoAttesa(th.waitReason), th.waitId, th.pc, th.ra, th.entry,
                        th.currentPriority);
        for (const auto &s : ee.semaphores)
            std::printf("[sor] semaforo %d: conto %d\n", s.id, s.count);
        std::printf("[sor] grafica: DMA avviati %llu, copie GIF %llu, scritture GS %llu, scritture VIF %llu\n",
                    (unsigned long long)rt->memory().dmaStartCount(), (unsigned long long)rt->memory().gifCopyCount(),
                    (unsigned long long)rt->memory().gsWriteCount(), (unsigned long long)rt->memory().vifWriteCount());
        {
            const GSRegisters &g = rt->memory().gs();
            std::printf("[sor] GS registri: pmode=0x%llx smode2=0x%llx dispfb1=0x%llx display1=0x%llx dispfb2=0x%llx display2=0x%llx bgcolor=0x%llx\n",
                        (unsigned long long)g.pmode, (unsigned long long)g.smode2, (unsigned long long)g.dispfb1,
                        (unsigned long long)g.display1, (unsigned long long)g.dispfb2, (unsigned long long)g.display2,
                        (unsigned long long)g.bgcolor);
            sorGsRapporto();
        }
        const auto iop = rt->iopDebugSnapshot();
        std::printf("[sor] IOP: cicli %llu, istruzioni %llu, moduli caricati %u, thread %u, server RPC %u\n",
                    (unsigned long long)iop.emulatorCycles, (unsigned long long)iop.emulatorInstructions,
                    iop.emulatorLoadedModules, iop.emulatorThreads, iop.emulatorRpcServers);
        for (const auto &d : iop.diagnostics)
            std::printf("[sor] IOP diagnostica: %s\n", d.c_str());
        std::fflush(stdout);
    }
}

int main(int argc, char *argv[])
{
    // No arguments (12/12/2026): started by itself, with a double-click and no launcher. The window shows, the run log
    // goes to logs\run-1.txt as with the launcher, and the start screen chooses the disc (pc/sor_disco.cpp).
    extern int sorImportCommand(const std::string &);
    if (argc == 2 && std::string(argv[1]).rfind("--data-", 0) == 0)
        return sorImportCommand(argv[1]);
    const bool direct = argc < 2;
    if (direct)
        sorDiscoDiretto();
    // SOR_LOG=<file> (set by the launcher, always): everything the game prints goes to that file, so a problem
    // can be read afterwards. Unbuffered, so the last lines are there even after a crash.
    if (const char *log = std::getenv("SOR_LOG"); log && *log && std::freopen(log, "w", stdout))
    {
        std::setvbuf(stdout, nullptr, _IONBF, 0);
        _dup2(_fileno(stdout), _fileno(stderr));
        std::setvbuf(stderr, nullptr, _IONBF, 0);
    }
    // sor-gs.dll keeps replacement and saved textures in textures\<serial> (SORGS_SERIAL): the disc this program was
    // built for (sor.exe SLES-52950, sor-usa.exe SLUS-20902), unless the launcher already set it. Put in both the C
    // library's and Windows' own list, before sor-gs.dll is loaded (gs_pcsx2_mirror.cpp, LoadLibraryA).
    if (const char *s = std::getenv("SORGS_SERIAL"); !s || !*s)
    {
        _putenv("SORGS_SERIAL=" SOR_DISC_SERIAL);
        SetEnvironmentVariableA("SORGS_SERIAL", SOR_DISC_SERIAL);
    }
    std::printf("[sor] disc %s\n", SOR_DISC_SERIAL);
    // The start screen (pc/sor_inizio.cpp, test version: start-screen.on beside the game) waits for the player before
    // the game runs: the black box then starts after it, or it would read the wait as a freeze (no picture in 60 s).
    const bool startScreen = sorSchermataInizialeAccesa();
    if (!startScreen)
        sorBlackboxStart();
    else
        sorSettingsEarly(); // SPEED TESTS' VU1 ENGINE and TIMINGS, read by the engine before the start screen
    sorProfiloAvvia();
    // Solo il thread del gioco (vedi ps2_runtime.cpp) e questo, che mostra le immagini, stanno sopra il normale:
    // con tutto il processo sopra il normale gli altri programmi del PC restavano fermi anche per decine di secondi.
    // SOR_PRIORITA_ALTA=1: tutto il processo sopra il normale, per misurare senza il disturbo di altri programmi.
    sorAlzaPrioritaThread();
    if (std::getenv("SOR_PRIORITA_ALTA"))
        SetPriorityClass(GetCurrentProcess(), 0x00008000ul); // ABOVE_NORMAL_PRIORITY_CLASS
    {
        // Not slowed down by Windows when hidden or silent (see SetProcessInformation above): Version 1,
        // ControlMask EXECUTION_SPEED | IGNORE_TIMER_RESOLUTION, StateMask 0 = neither of the two.
        unsigned long stato[3] = {1ul, 0x1ul | 0x4ul, 0ul};
        SetProcessInformation(GetCurrentProcess(), 4 /* ProcessPowerThrottling */, stato, sizeof(stato));
    }
    const char *testSeconds = std::getenv("SOR_DISC_TEST_SECONDS");
    const int secondi = direct ? (testSeconds ? std::atoi(testSeconds) : 0) : argc >= 4 ? std::atoi(argv[3]) : 60;
    if (secondi > 0)
    {
        std::thread([secondi]()
                    {
                        for (int t = 10; t < secondi; t += 10)
                        {
                            std::this_thread::sleep_for(std::chrono::seconds(10));
                            rapporto(t);
                        }
                        std::this_thread::sleep_for(std::chrono::seconds(secondi % 10 ? secondi % 10 : 10));
                        rapporto(secondi);
                        sorProfiloScrivi();
                        sorStampaTraccia();
                        std::cout << "\n[sor] tempo massimo di " << secondi << " s raggiunto: chiudo" << std::endl;
                        std::cout.flush();
                        std::cerr.flush();
                        sorGpuMirrorClose();
                        std::_Exit(3); })
            .detach();
    }
    const char *finestra = std::getenv("SOR_FINESTRA");
    if (!finestra || std::string(finestra) != "1")
    {
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
    }
    try
    {
#if defined(PS2X_ENABLE_DEBUG_UI)
        PS2DebugPanel debugPanel; // before runtime: the runtime's destructor may still call its shutdown
#endif
        PS2Runtime runtime;
        // SOR_VU1 (launcher: CHEATS AND TOOLS FOR TESTS > VU1 ENGINE): PCSX2's microVU instead of our VU1, or both
        // compared (pc/sor_vu1.cpp). Before runtime.initialize(): VU1 memory may be sor-vu.dll's.
        sorVu1Installa(runtime.memory());
        g_runtime.store(&runtime);
        sorBlackboxSetRuntime(&runtime);
        sorProveAvvia(&runtime);
#if defined(PS2X_ENABLE_DEBUG_UI)
        // Engine panel (debug tool, the launcher's hidden DEBUG page): with SOR_DEBUG_PANEL=1 F12 opens and closes
        // PS2Recomp's "Runtime Debugger" in the game window (CPU, threads, kernel, IOP, GS, memory...). Without it
        // nothing is registered and ImGui is never started.
        if (const char *p = std::getenv("SOR_DEBUG_PANEL"); p && p[0] == '1')
        {
            debugPanel.setVisible(false);
            runtime.setDebugUiCallbacks(
                [](PS2Runtime &, void *u) { static_cast<PS2DebugPanel *>(u)->initialize(); },
                [](PS2Runtime &rt, void *u)
                {
                    PS2DebugPanel *panel = static_cast<PS2DebugPanel *>(u);
                    const bool before = panel->isVisible();
                    panel->draw(rt); // F12 inside
                    if (panel->isVisible() != before)
                    {
                        sorPannelloSopraGs(panel->isVisible());
                        std::printf("[sor] engine panel %s\n", panel->isVisible() ? "opened" : "closed");
                        std::fflush(stdout);
                    }
                },
                [](PS2Runtime &, void *u) { static_cast<PS2DebugPanel *>(u)->shutdown(); },
                &debugPanel);
            std::printf("[sor] engine panel: on (F12 opens and closes it)\n");
            std::fflush(stdout);
        }
#endif
        sorFastControllers();
        if (!runtime.initialize("Shadow of Rome"))
        {
            std::cerr << "[sor] runtime non inizializzato" << std::endl;
            sorBlackboxFatal("fatal", "the runtime did not start");
            return 1;
        }
        // Esc can be an action's key (pc/sor_tasti.cpp) and frees the mouse pointer (pc/sor_mouse.cpp): it must not
        // close the window.
        SetExitKey(KEY_NULL);
        if (startScreen)
        {
            if (!sorSchermataIniziale())
            {
                std::cout << "[sor] closed on the start screen" << std::endl;
                std::cout.flush();
                std::cerr.flush();
                std::_Exit(0);
            }
            sorBlackboxStart();
        }
        const std::string elfPath = direct ? std::string(sorDiscoElf()) : std::string(argv[1]);
        const std::string isoPath = direct ? std::string(sorDiscoIso()) : argc >= 3 ? std::string(argv[2]) : std::string();
        sorFogliAllAvvio(isoPath);
        if (!runtime.loadELF(elfPath))
        {
            std::cerr << "[sor] ELF non caricato: " << elfPath << std::endl;
            sorBlackboxFatal("fatal", "the game file did not load");
            return 1;
        }
        // Il gioco tiene lo stack del thread principale in 0x1FF8000..0x2000000 e altri
        // stack subito sotto: gli stack delle callback del runtime (vsync, allarmi, ...)
        // partirebbero dalla cima della RAM e lo sovrascriverebbero. Li mettiamo in
        // 0x80000..0x100000 (memoria del kernel PS2, che il gioco non usa).
        // The runtime's RPC/TLS/boot-mode pools (32 KB) take the top of that region, 0xF8000..0x100000: at their old
        // place, 0x1F00000..0x1F30FFF, they were inside the game's own heap (0x1C12000..0x1FDB800) and every RPC call
        // overwrote game data there (in area 088 a drawing packet: HUD, text and fog flickered). SOR_RPC_POOL=<hex>
        // puts the block somewhere else, only for tests (SOR_RPC_POOL=1F0F000 = the old place of the server slots).
        uint32_t poolBase = 0x000F8000u;
        if (const char *pool = std::getenv("SOR_RPC_POOL"))
        {
            const unsigned long v = std::strtoul(pool, nullptr, 16);
            if (v >= 0x10000ul && v <= 0x2000000ul - 0x8000ul && (v & 0xFul) == 0ul)
                poolBase = static_cast<uint32_t>(v);
            std::cout << "[sor] runtime pools at 0x" << std::hex << poolBase << std::dec << " (SOR_RPC_POOL test)" << std::endl;
        }
        sorSetRuntimePoolBase(poolBase);
        runtime.setAsyncCallbackStackRegion(shadowAt[2] + shadowPage, 0x000F8000u);
        // Il heap del runtime sta nella memoria del kernel PS2 (0x10000..0x34000, poi le ombre delle lettere): SetupHeap
        // del gioco lo metterebbe subito dopo il programma, dove il gioco tiene i suoi dati.
        runtime.pinGuestHeap(0x00010000u, shadowAt[0]);
        sorInstallaSostituzioni(runtime);
        sorOimInstalla(runtime);
        sorTrucchiInstalla(runtime);
        sorCameraInstalla(runtime); // after the cheats: it chains their hook on wbuf_swap
        sorSalvaRapidoInstalla(runtime); // after the free camera: it chains the same hook
        sorAttoriInstalla(runtime);      // after the quick save: it chains the same hook
        sorVignettaInstalla(runtime);
        sorFontOmbraInstalla(runtime);
        sorPalselectInstalla(runtime);
        sorMouseInstalla(runtime);
        sorTextureTagInstalla(runtime); // after the actor list: it chains the same hook on wbuf_swap
        sorBlackboxInstall(runtime);
        if (!isoPath.empty())
        {
            PS2Runtime::IoPaths paths = PS2Runtime::getIoPaths();
            paths.cdImage = std::filesystem::u8path(isoPath);
            // The European disc installed (its index as the disc image): the memory cards stay in disco\, where the
            // saves made with the disc image are, not beside the installed game file (the runtime's default).
            if (paths.cdImage.filename() == "sor-eu.index" || paths.cdImage.filename() == "sor.index")
            {
                paths.mcRoot = std::filesystem::u8path(sorDiscoCarteInstallato());
                std::cout << "[sor] installed disc: memory cards in " << paths.mcRoot.string() << std::endl;
                // loadELF's IOP reset (MCSERV) already made empty mc0 and mc1 beside the game file: removed, if empty.
                std::error_code ec;
                if (paths.mcRoot.parent_path() != paths.elfDirectory)
                    for (const char *card : {"mc0", "mc1"})
                        if (std::filesystem::is_empty(paths.elfDirectory / card, ec) && !ec)
                            std::filesystem::remove(paths.elfDirectory / card, ec);
            }
            PS2Runtime::setIoPaths(paths);
            std::cout << "[sor] immagine del disco: " << PS2Runtime::getIoPaths().cdImage.string() << std::endl;
        }
        runtime.run();
        std::cout << "[sor] run() finito" << std::endl;
        if (!sorBlackboxClosedByUser())
            sorBlackboxFatal("stopped", "the game stopped by itself, the window was not closed");
        rapporto(-1);
        sorStampaTraccia();
        std::cout.flush();
        std::cerr.flush();
        sorGpuMirrorClose();
        std::_Exit(0);
    }
    catch (const std::exception &e)
    {
        std::cerr << "[sor] eccezione: " << e.what() << std::endl;
        sorBlackboxFatal("fatal", e.what());
    }
    catch (...)
    {
        std::cerr << "[sor] eccezione sconosciuta" << std::endl;
        sorBlackboxFatal("fatal", "unknown C++ exception");
    }
    std::cout.flush();
    std::cerr.flush();
    sorGpuMirrorClose();
    std::_Exit(1);
}
