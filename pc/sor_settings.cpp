// SETTINGS, the start screen's settings page (11/12/2026; its skeleton read and approved by the author the same day).
//
// What it is: the page the start screen's SETTINGS opens. It replaces, section by section, the pages of the separate
// launcher (ShadowOfRome.exe, the one file antivirus programs flag). The sections, side by side under the title
// (Q / E, L1 / R1 or a click): GRAPHICS, OPTIONS, CONTROLS, DEBUG and SPEED TESTS, with the same rows, values and
// file keys as the launcher's GRAPHICS, DEBUG and SPEED TESTS pages and the settings of its OPTIONS and CONTROLS pages, so the two agree while both exist.
//
// The look (the author's words, 11/12/2026): a background of dark, almost black red, like the launcher's band; the
// title at the top, cut off from the settings by a straight gold line that stops before the window's edges; a gold
// line down the middle; on the left the list of settings, which scrolls when there are many; on the right a picture
// (for now a stand-in that shows where it goes) and what the chosen setting does, in player words; the chosen row
// marked as in the menu (the see-through red bar with the thin gold frame). Every position and size is a number in
// start-screen.ini (the settings_ keys, added to the file when missing), read again within a second of a save.
//
// How a choice reaches the game:
//   1. When the page opens it reads launcher.ini beside the game (the launcher's own file, same keys and defaults).
//   2. Left / right change a row's value; nothing is written yet.
//   3. APPLY writes the changed keys into launcher.ini (every other line stays as it is) and video= into
//      settings.ini (the game's own file: the game's saved 50/60 wins over SOR_60HZ, see Launcher.cs WriteGameVideo).
//      BACK, Esc or the pad's circle go back to the menu; choices not applied are dropped.
//   4. START puts the saved choices into the game's environment, the same variables the launcher sets at PLAY
//      (SOR_GRAPHICS, SOR_WIDESCREEN, SOR_60HZ, SORGS_SHARPNESS, SORGS_FXAA, SORGS_VSYNC, SORGS_OSD, SOR_NO_POST,
//      SOR_NO_VIGNETTE, SOR_NO_HAZE, SOR_NO_DOF, SOR_FOV), before the game reads them. SCREEN is the one read earlier
//      (the window takes its shape before the menu, ps2_runtime.cpp): main_sor.cpp reads it again and the window
//      follows.
//
// Keys on the page: up / down (W S, D-pad, left stick) choose a row; left / right (A D, D-pad, stick) change it;
// Enter, Space or the pad's cross: the next value, or APPLY / BACK; Esc, Backspace or the pad's circle: BACK. The
// mouse: pointing chooses, a click on a row gives the next value (on the arrow before it, or a right click: the one
// before), the wheel scrolls. F11 / Alt+Enter: full screen, as in the menu (sor_inizio.cpp).
//
// Checks without a window: SOR_START_SCREEN_PHOTO with SOR_START_SCREEN_PAGE=settings (and SOR_START_SCREEN_ROW=<n>,
// the chosen row) draws this page into the photo. SOR_SETTINGS_TEST=<ini>: a hidden test run puts that file's
// choices into the environment as START would (instead of launcher.ini), so its log shows the game took them.
// The letters are the menu's font, loaded with its first 95 characters only: every word drawn here is plain ASCII.

#include "sor_settings.h"
#include "sor_menutasti.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

// kernel32 (windows.h is left out: its names clash with raylib's).
extern "C" __declspec(dllimport) int __stdcall SetEnvironmentVariableA(const char *name, const char *value);

bool sorWidescreenOn(); // main_sor.cpp: the shape of the window and of the camera (SOR_WIDESCREEN)
bool sorUltrawideOn();
bool sorSuperwideOn();
void sorWideReread(); // main_sor.cpp: SOR_WIDESCREEN read again
void sorSchermoIntero(void *finestra); // sor_profilo.cpp: full screen / window (F11)
void sorAzioneUpdates();                 // sor_azioni.cpp: OPTIONS > UPDATES
void sorAzioneReport();                  // sor_azioni.cpp: OPTIONS > REPORT A PROBLEM
bool sorAzioneMessaggio(std::string &out); // sor_azioni.cpp: an action's newest message, once
int sorSalviElenco();                    // sor_azioni.cpp: OPTIONS > SAVES, the copies read again: how many
std::string sorSalviQuando(int i);       // sor_azioni.cpp: copy i's time, "11 DEC 21:48"
std::string sorSalviCosa(int i);         // sor_azioni.cpp: copy i's disc and why, "EUROPEAN - AT PLAY"
std::string sorSalviDisco(int i);        // sor_azioni.cpp: copy i's disc
void sorSalviCopiaOra();                 // sor_azioni.cpp: COPY NOW
int sorSalviRimetti(int i);              // sor_azioni.cpp: PUT BACK copy i; where it is in the list after
void sorSalviApri();                     // sor_azioni.cpp: OPEN THE FOLDER
void sorSalviDaVecchia();                // sor_azioni.cpp: FROM AN OLD FOLDER (Windows' window to choose)
void sorSalviDaPcsx2();                  // sor_azioni.cpp: FROM PCSX2
void sorSalviAllAvvio();                 // sor_azioni.cpp: the copy at START
void sorSalviProva(const char *steps);   // sor_azioni.cpp: tests (SOR_SAVES_TEST)
void sorModsCartella();                  // sor_mods.cpp: MODS > MODS FOLDER
int sorModsTipi();                       // sor_mods.cpp: MODS > MODS, the kinds of pictures
const char *sorModsTipo(int k);          //   a kind's name (HUD, WEAPONS...)
std::string sorModsAnteprima(int k);     //   a picture of that kind ("": none yet)
void sorModsModifica(int k);             //   EDIT: its kit folder
void sorModsSostituisci(int k);          //   REPLACE: its pack folder
void sorModsOriginale(int k);            //   ORIGINAL: his put aside, the game's own back
std::vector<std::string> sorModsFontElenco(); // the fonts (folders of letters)
void sorModsFontModifica(const std::string &f);
void sorModsFontOriginale(const std::string &f);
bool sorModsMessaggio(std::string &out); // sor_mods.cpp: their newest message, once
void sorModsAllAvvio();                  // sor_mods.cpp: START: the kit packed again when a drawing is newer
void sorModsProva(const char *steps);    // sor_mods.cpp: tests (SOR_MODS_TEST)
unsigned sorCarattereTasto(int scan);    // sor_disco.cpp: the character on this keyboard's key at a place

#define SOR_COUNT(a) static_cast<int>(sizeof(a) / sizeof((a)[0]))

namespace
{
    // One value of a row: what the player reads, the keys it writes into launcher.ini, and what it does.
    struct Value
    {
        const char *label; // "DIRECTX 12"
        const char *keys;  // "graphics=gpu api=2": the launcher.ini lines this value writes
        const char *about; // what this value does, shown under the row's own words ("" = nothing more)
    };

    // One row of the list.
    struct Row
    {
        const char *name;   // "RENDERER"
        const char *about;  // what the row is for, in player words
        bool needsCard;     // greyed (and left as it is) when RENDERER is PROCESSOR
        const Value *values;
        int count;
        const char *credit; // a small line naming another author's work it is built on ("" = none)
    };

    const Value vRenderer[] = {
        {"DIRECTX 11", "graphics=gpu api=1", "The video card through DirectX 11. Try it if DirectX 12 shows problems on your PC."},
        {"DIRECTX 12", "graphics=gpu api=2", "The video card through DirectX 12. The default."},
        {"VULKAN", "graphics=gpu api=3", "The video card through Vulkan, another way to use it. Try it if DirectX shows problems."},
        {"PROCESSOR", "graphics=cpu", "No video card: the processor draws the picture, as in version 0.0.7. Slower, at the PS2's own size; the rows in grey need the video card."},
    };
    const Value vResolution[] = {
        {"1X", "scale=1", "The PS2's own size."}, {"2X", "scale=2", ""}, {"3X", "scale=3", ""},
        {"4X", "scale=4", "Lighter: try it if the game is slow."}, {"6X", "scale=6", "The default. Needs a good video card: if the game is slow, choose 4X."},
        {"8X", "scale=8", "The smoothest edges. Needs a strong video card."},
    };
    const Value vSharpness[] = {
        {"OFF", "sharpness=0", "As on the PS2."}, {"LOW", "sharpness=1", ""}, {"HIGH", "sharpness=2", "The default."},
    };
    const Value vAntialiasing[] = {
        {"FXAA", "antialiasing=fxaa", "The default."}, {"OFF", "antialiasing=off", ""},
    };
    const Value vScreen[] = {
        {"4:3", "screen=4:3", "As on the PS2."},
        {"16:9", "screen=16:9", "For most screens. The default."},
        {"21:9", "screen=21:9", "For ultrawide screens. Not made for this game: some views may show flaws. Needs the video card."},
    };
    const Value vFrameRate[] = {
        {"60 FPS", "framerate=60", "Smoother. The default."}, {"50 FPS", "framerate=50", "As the European PS2 disc runs."},
    };
    const Value vVsync[] = {
        {"ON", "vsync=1", "The default."}, {"OFF", "vsync=0", "The picture may be cut in two when the camera turns fast."},
    };
    const Value vOsd[] = {
        {"OFF", "osd=0", "The default."}, {"ON", "osd=1", ""},
    };
    const Value vPost[] = {
        {"CLEAN", "nopost=1", "Blur, glow, grain and the pale fog are not drawn: a sharper, clearer picture. The water, the fades and the dim fog of forests, rivers and caves stay. The default."},
        {"NO GRAIN", "nopost=0 vignette=0", "As on the PS2, without the grain and the haze."},
        {"ORIGINAL", "nopost=0 vignette=1", "As on the PS2."},
    };
    const Value vFov[] = {
        {"ORIGINAL", "fov=100", "As on the PS2."}, {"+10%", "fov=110", ""}, {"+20%", "fov=120", ""},
        {"+30%", "fov=130", "The default."},
    };

    enum : int
    {
        ROW_RENDERER, ROW_RESOLUTION, ROW_SHARPNESS, ROW_ANTIALIASING, ROW_SCREEN, ROW_FRAMERATE, ROW_VSYNC, ROW_OSD,
        ROW_POST, ROW_FOV, ROW_APPLY, ROW_BACK, ROW_COUNT
    };

    // The GRAPHICS section: the launcher's GRAPHICS rows, in its order (Launcher.cs GItems), then APPLY and BACK.
    const Row kGraphics[ROW_COUNT] = {
        {"RENDERER", "What draws the picture.", false, vRenderer, SOR_COUNT(vRenderer), ""},
        {"RESOLUTION", "How many times bigger than the PS2's picture the game is drawn. Higher is sharper, with smoother edges; if the game slows down, choose a lower one.", true, vResolution, SOR_COUNT(vResolution), ""},
        {"SHARPNESS", "How crisp textures and edges look.", true, vSharpness, SOR_COUNT(vSharpness), ""},
        {"ANTIALIASING", "FXAA smooths jagged edges.", true, vAntialiasing, SOR_COUNT(vAntialiasing), ""},
        {"SCREEN", "The shape of the picture. Films always stay 4:3.", false, vScreen, SOR_COUNT(vScreen), ""},
        {"FRAME RATE", "Pictures per second.", false, vFrameRate, SOR_COUNT(vFrameRate), ""},
        {"VSYNC", "Every picture waits for the screen, so it is never cut in two.", true, vVsync, SOR_COUNT(vVsync), ""},
        {"FPS COUNTER", "Frames per second and a graph of the time of each picture, at the top right, for checking the game's speed. F6 turns it on and off while you play, and the game keeps your choice.", true, vOsd, SOR_COUNT(vOsd), ""},
        {"POST EFFECTS", "The game's own full-screen filters.", false, vPost, SOR_COUNT(vPost), "CLEAN: idea by Gabominated (his PCSX2 patch Disable Post-Processing Effects), used with permission."},
        {"FIELD OF VIEW", "How wide the playing camera sees. Films and the game's own scenes stay as they are.", false, vFov, SOR_COUNT(vFov), ""},
        {"APPLY", "Save these choices. The game uses them when you choose START.", false, nullptr, 0, ""},
        {"BACK", "Back to the menu. Choices not saved with APPLY are dropped.", false, nullptr, 0, ""},
    };

    // ---- OPTIONS: the launcher's OPTIONS rows that are settings (DISPLAY, the two volumes, SMOOTH AUDIO), with its
    // keys and defaults. A key written "@name=v" goes into the game's own settings.ini (bgm=, se=, as Launcher.cs
    // WriteGameVols: the game reads its volumes there); the others into launcher.ini. ----
    const Value vDisplay[] = {
        {"WINDOW", "display=window", "A window you can move and resize."},
        {"FULL SCREEN", "display=fullscreen", "The whole screen."},
    };
    const Value vMusic[] = {
        {"0", "@bgm=0", "Music and films silent."}, {"1", "@bgm=1", ""}, {"2", "@bgm=2", ""}, {"3", "@bgm=3", "The default."},
        {"4", "@bgm=4", ""}, {"5", "@bgm=5", ""}, {"6", "@bgm=6", ""}, {"7", "@bgm=7", ""},
        {"8", "@bgm=8", ""}, {"9", "@bgm=9", ""}, {"10", "@bgm=10", "The loudest."},
    };
    const Value vEffects[] = {
        {"0", "@se=0", "Sound effects silent."}, {"1", "@se=1", ""}, {"2", "@se=2", ""}, {"3", "@se=3", "The default."},
        {"4", "@se=4", ""}, {"5", "@se=5", ""}, {"6", "@se=6", ""}, {"7", "@se=7", ""},
        {"8", "@se=8", ""}, {"9", "@se=9", ""}, {"10", "@se=10", "The loudest."},
    };
    const Value vSmooth[] = {
        {"ON", "smoothaudio=1", "The default."},
        {"OFF", "smoothaudio=0", "The old sound: it may crackle when the game slows down."},
    };

    enum : int
    {
        OPT_DISPLAY, OPT_MUSIC, OPT_EFFECTS, OPT_SMOOTH, OPT_SAVES, OPT_UPDATES, OPT_REPORT, OPT_APPLY, OPT_BACK, OPT_COUNT
    };

    const Row kOptions[OPT_COUNT] = {
        {"DISPLAY", "Window or full screen. F11 or Alt+Enter switch it while you play, too.", false, vDisplay, SOR_COUNT(vDisplay), ""},
        {"MUSIC VOLUME", "The volume of the music and of the films, from 0 to 10. The game's own options change it too.", false, vMusic, SOR_COUNT(vMusic), ""},
        {"EFFECTS VOLUME", "The volume of the sound effects: blows, voices, the crowd. From 0 to 10. The game's own options change it too.", false, vEffects, SOR_COUNT(vEffects), ""},
        {"SMOOTH AUDIO", "Keeps the sound smooth when the game slows down for a moment, instead of crackling.", false, vSmooth, SOR_COUNT(vSmooth), ""},
        // Rows with no values are actions: ENTER or a click runs them at once (sor_azioni.cpp).
        {"SAVES", "Your saved games: copy them, put an older copy back, or bring them from an old folder or from PCSX2. Its choices are on the right.", false, nullptr, 0, ""},
        {"UPDATES", "Asks GitHub whether a newer version of the port is out. Press ENTER; if there is one, press it again to open its download page.", false, nullptr, 0, ""},
        {"REPORT A PROBLEM", "Makes a zip on your desktop with the logs and your settings, and opens the GitHub page for a new problem: drag the zip into it. It helps a lot to find the problem. No saves and no names go in.", false, nullptr, 0, ""},
        {"APPLY", "Save these choices. The game uses them when you choose START.", false, nullptr, 0, ""},
        {"BACK", "Back to the menu. Choices not saved with APPLY are dropped.", false, nullptr, 0, ""},
    };


    // ---- CONTROLS: the launcher's CONTROLS rows that are settings, with its keys and defaults (Launcher.cs, the
    // Saved... properties). The keyboard and controller maps stay in the launcher for now. ----
    const Value vButtons[] = {
        {"AS PS2", "swap=0", "Cross confirms, circle goes back. The default."},
        {"SWAPPED", "swap=1", "Circle confirms, cross goes back, as on Japanese consoles. The controller only."},
    };
    const Value vCamera[] = {
        {"FREE", "camera=free", "You turn it everywhere, with the mouse and the controller. The default."},
        {"MIXED", "camera=mixed", "Free with the mouse, the game's own views with the controller."},
        {"ORIGINAL", "camera=original", "The game's own views, as on the PS2."},
    };
    const Value vVertical[] = {
        {"NORMAL", "invert_y=0", "The default."}, {"INVERTED", "invert_y=1", ""},
    };
    const Value vHorizontal[] = {
        {"NORMAL", "invert_x=0", "The default."}, {"INVERTED", "invert_x=1", ""},
    };
    const Value vMouseLook[] = {
        {"ON", "mouse_look=1", "The default."}, {"OFF", "mouse_look=0", "The mouse does nothing in the game."},
    };
    const Value vMouseSpeed[] = {
        {"1", "mouse_speed=1", "The slowest."}, {"2", "mouse_speed=2", ""}, {"3", "mouse_speed=3", ""}, {"4", "mouse_speed=4", ""},
        {"5", "mouse_speed=5", "The default."}, {"6", "mouse_speed=6", ""}, {"7", "mouse_speed=7", ""}, {"8", "mouse_speed=8", ""},
        {"9", "mouse_speed=9", ""}, {"10", "mouse_speed=10", "The fastest."},
    };
    const Value vMouseY[] = {
        {"NORMAL", "mouse_invert_y=0", "The default."}, {"INVERTED", "mouse_invert_y=1", "Moving the mouse forward looks down."},
    };
    const Value vToggle[] = {
        {"OFF", "toggle=off", "No button works this way. The default."}, {"CROSS", "toggle=cross", ""}, {"CIRCLE", "toggle=circle", ""}, {"SQUARE", "toggle=square", ""},
        {"TRIANGLE", "toggle=triangle", ""}, {"L1", "toggle=l1", ""}, {"R1", "toggle=r1", ""}, {"L2", "toggle=l2", ""},
        {"R2", "toggle=r2", ""}, {"L3", "toggle=l3", ""}, {"R3", "toggle=r3", ""},
    };
    const Value vHitMarker[] = {
        {"ALWAYS", "hit_marker=1", "Also without locking on, in the middle of the screen. The default."},
        {"LOCK-ON ONLY", "hit_marker=0", "Only on the enemy you lock on."},
    };
    const Value vVibration[] = {
        {"ON", "vibration=1", "The default."}, {"OFF", "vibration=0", ""},
    };

    enum : int
    {
        CTL_KEYBOARD, CTL_CONTROLLER, CTL_BUTTONS, CTL_CAMERA, CTL_VERTICAL, CTL_HORIZONTAL, CTL_MOUSE_LOOK, CTL_MOUSE_SPEED, CTL_MOUSE_Y, CTL_TOGGLE,
        CTL_VIBRATION, CTL_HIT_MARKER,
        CTL_APPLY, CTL_BACK, CTL_COUNT
    };

    const Row kControls[CTL_COUNT] = {
        {"KEYBOARD", "Choose the key for every action. Mouse buttons and the wheel work too.", false, nullptr, 0, ""},
        {"CONTROLLER", "Choose the button for every action on the controller.", false, nullptr, 0, ""},
        {"BUTTONS", "Which of cross and circle confirms.", false, vButtons, SOR_COUNT(vButtons), ""},
        {"CAMERA", "Who moves the camera in places where the game has a view of its own.", false, vCamera, SOR_COUNT(vCamera), ""},
        {"VERTICAL", "The camera up and down on the right stick.", false, vVertical, SOR_COUNT(vVertical), ""},
        {"HORIZONTAL", "The camera left and right on the right stick.", false, vHorizontal, SOR_COUNT(vHorizontal), ""},
        {"MOUSE LOOK", "Turn the camera with the mouse.", false, vMouseLook, SOR_COUNT(vMouseLook), ""},
        {"MOUSE SPEED", "How fast the mouse turns the camera, from 1 to 10.", false, vMouseSpeed, SOR_COUNT(vMouseSpeed), ""},
        {"MOUSE Y", "The camera up and down with the mouse.", false, vMouseY, SOR_COUNT(vMouseY), ""},
        {"TOGGLE", "A button you press once instead of holding it down; press it again to let go.", false, vToggle, SOR_COUNT(vToggle), ""},
        {"VIBRATION", "The controller's vibration.", false, vVibration, SOR_COUNT(vVibration), ""},
        {"HIT MARKER", "Four short lines when your blow lands, red when it kills.", false, vHitMarker, SOR_COUNT(vHitMarker), ""},
        {"APPLY", "Save these choices. The game uses them when you choose START.", false, nullptr, 0, ""},
        {"BACK", "Back to the menu. Choices not saved with APPLY are dropped.", false, nullptr, 0, ""},
    };

    // ---- DEBUG: the launcher's DEBUG page (cheats and tools for tests), its keys, all OFF by default. ----
    const Value vInvincibleDbg[] = {{"OFF", "debug_invincible=0", "The default."}, {"ON", "debug_invincible=1", ""}};
    const Value vWeaponsDbg[] = {{"OFF", "debug_weapons=0", "The default."}, {"ON", "debug_weapons=1", ""}};
    const Value vOnehitDbg[] = {{"OFF", "debug_onehit=0", "The default."}, {"ON", "debug_onehit=1", "Any hit kills, even you."}};
    const Value vMoneyDbg[] = {{"OFF", "debug_money=0", "The default."}, {"ON", "debug_money=1", "Salvo and gold full, and saved: your save keeps them for good."}};
    const Value vUnlockDbg[] = {{"OFF", "debug_unlock=0", "The default."}, {"ON", "debug_unlock=1", "Options and salvos open, and saved: your save keeps them for good."}};
    const Value vNofilmsDbg[] = {{"OFF", "debug_nofilms=0", "The default."}, {"ON", "debug_nofilms=1", ""}};
    const Value vFreecamDbg[] = {{"OFF", "debug_freecam=0", "The default."}, {"ON", "debug_freecam=1", "F8 in the game. 1-9 jump to a saved point, Ctrl+1-9 save one."}};
    const Value vWireframeDbg[] = {{"OFF", "debug_wireframe=0", "The default."}, {"ON", "debug_wireframe=1", "F7 in the game. Works only with DIRECTX 11 in GRAPHICS."}};
    const Value vPanelDbg[] = {{"OFF", "debug_panel=0", "The default."}, {"ON", "debug_panel=1", "F12 in the game window."}};
    const Value vActorsDbg[] = {{"OFF", "debug_actors=0", "The default."}, {"ON", "debug_actors=1", "F10 in the game writes it to attori.txt. For developers and modders."}};

    enum : int
    {
        DBG_INVINCIBLE, DBG_WEAPONS, DBG_ONEHIT, DBG_MONEY, DBG_UNLOCK, DBG_NOFILMS, DBG_FREECAM, DBG_WIREFRAME, DBG_PANEL, DBG_ACTORS,
        DBG_APPLY, DBG_BACK, DBG_COUNT
    };

    // The names pc/sor_trucchi.cpp knows (SOR_CHEATS), per row; "" = the row passes its own variable.
    const char *const kCheats[] = {"invincible", "weapons", "onehit", "salvo,gold", "unlock,allsalvos", "nofilms", "", "", "", ""};

    const Row kDebug[DBG_COUNT] = {
        {"INVINCIBLE", "You take no damage.", false, vInvincibleDbg, 2, "Use a separate save: some of these options change it for good."},
        {"WEAPONS", "All the weapons at once.", false, vWeaponsDbg, 2, "Use a separate save: some of these options change it for good."},
        {"ONE HIT", "Every enemy falls with one blow.", false, vOnehitDbg, 2, "Use a separate save: some of these options change it for good."},
        {"MONEY", "Lots of money.", false, vMoneyDbg, 2, "Use a separate save: some of these options change it for good."},
        {"UNLOCK ALL", "Opens everything locked in the game.", false, vUnlockDbg, 2, "Use a separate save: some of these options change it for good."},
        {"NO FILMS", "Skips the films.", false, vNofilmsDbg, 2, ""},
        {"FREE CAMERA", "Moves the camera freely around the scene.", false, vFreecamDbg, 2, ""},
        {"WIREFRAME", "Draws the models as lines, for testing.", false, vWireframeDbg, 2, ""},
        {"ENGINE PANEL", "A panel with the engine's numbers while you play.", false, vPanelDbg, 2, ""},
        {"ACTOR LIST", "The list of the characters in the scene.", false, vActorsDbg, 2, ""},
        {"APPLY", "Save these choices. The game uses them when you choose START.", false, nullptr, 0, ""},
        {"BACK", "Back to the menu. Choices not saved with APPLY are dropped.", false, nullptr, 0, ""},
    };

    // ---- SPEED TESTS: the launcher's SPEED TESTS page (OPTIONS > SPEED TESTS), for tests: its keys and defaults. ----
    const Value vVu1[] = {
        {"OURS", "vu1engine=nostro", "Our own engine, the old one."},
        {"PCSX2", "vu1engine=pcsx2", "PCSX2's engine: the same pictures, faster. Needs a processor with AVX2. The default."},
        {"COMPARE", "vu1engine=confronto", "Both, compared in the log. Slow."},
    };
    const Value vTimings[] = {
        {"OFF", "timings=0", "The default."}, {"ON", "timings=1", "VU1 and VIF times in the log, every few seconds."},
    };
    const Value vUpFix[] = {
        {"SPECIAL", "upscalefix=0", "Sharpest edges; glows can shift."},
        {"OFF", "upscalefix=1", ""},
        {"NORMAL", "upscalefix=2", ""},
        {"PCSX2'S OLD FIX", "upscalefix=3", "The fixes PCSX2 uses for this game."},
        {"SPECIAL AGGRESSIVE", "upscalefix=4", ""},
        {"NATIVE, NO SCALING", "upscalefix=5", ""},
        {"NATIVE + TEXTURE", "upscalefix=6", "Lights and glows in place."},
        {"NATIVE + ROUND SPRITE", "upscalefix=7", ""},
        {"NATIVE + MERGE SPRITE", "upscalefix=8", ""},
        {"NATIVE + SHARP BILINEAR", "upscalefix=9", ""},
        {"NATIVE + ALL THREE", "upscalefix=10", ""},
        {"SPECIAL + NATIVE", "upscalefix=11", "No far double outline, glows in place, fewest thin lines. The default."}
    };
    // What each UPSCALE FIX value passes to sor-gs.dll (Launcher.cs UpHp, UpNs, UpRs, UpMs, UpBl); "" = not set.
    struct UpFix
    {
        const char *halfPixel, *nativeScaling, *roundSprite, *mergeSprite, *bilinear;
    };
    const UpFix kUpFix[] = {
        {"", "", "", "", ""},
        {"0", "0", "", "", ""},
        {"1", "0", "", "", ""},
        {"5", "2", "", "", ""},
        {"3", "0", "", "", ""},
        {"5", "0", "", "", ""},
        {"4", "2", "", "", ""},
        {"4", "2", "2", "", ""},
        {"4", "2", "", "1", ""},
        {"4", "2", "", "", "2"},
        {"4", "2", "2", "1", "2"},
        {"2", "2", "", "", ""}
    };

    enum : int
    {
        SPD_VU1, SPD_TIMINGS, SPD_UPFIX, SPD_APPLY, SPD_BACK, SPD_COUNT
    };

    const Row kSpeed[SPD_COUNT] = {
        {"VU1 ENGINE", "Which engine draws the 3D models: PCSX2's (tested), ours, or both to compare them. A change is used from the next start of the game.", false, vVu1, SOR_COUNT(vVu1), ""},
        {"TIMINGS", "Writes how long each part of a picture takes, for speed tests. A change is used from the next start of the game.", false, vTimings, SOR_COUNT(vTimings), ""},
        {"UPSCALE FIX", "Fixes for thin lines and seams that appear at high resolutions. Look at edges and trees.", true, vUpFix, SOR_COUNT(vUpFix), ""},
        {"APPLY", "Save these choices. The game uses them when you choose START.", false, nullptr, 0, ""},
        {"BACK", "Back to the menu. Choices not saved with APPLY are dropped.", false, nullptr, 0, ""},
    };

    // ---- MODS: the launcher's MODS rows (Launcher.cs MItems) but TEXTURE VIEWER, with its keys and defaults; MODS
    // FOLDER and CUSTOM KIT are actions (pc/sor_mods.cpp). Shown alone, under the title MODS, from the menu's MODS. ----
    const Value vTexMods[] = {
        {"ON", "mods=1", "The texture packs in the mods folder are used. The default."},
        {"OFF", "mods=0", "The original pictures only."},
    };
    const Value vReshade[] = {
        {"ON", "reshade=1", "ReShade starts with the game (DirectX 11 and 12)."},
        {"OFF", "reshade=0", "No ReShade."},
    };
    const Value vTexDump[] = {
        {"OFF", "texdump=0", "To play. The default."},
        {"ON", "texdump=1", "Every picture the game shows is saved in the textures folder, then MODS > EDIT makes them ready to draw on. Slower: turn it off to play."},
    };

    enum : int
    {
        MOD_TEXTURES, MOD_RESHADE, MOD_DUMP, MOD_FOLDER, MOD_APPLY, MOD_BACK, MOD_COUNT
    };

    const Row kMods[MOD_COUNT] = {
        {"TEXTURE MODS", "Uses the texture mods: new pictures for the HUD, the menus, the weapons, the characters and the letters, from the packs made by others and from your own drawings made with MODS. ON is how the game starts: every mod it finds is shown. OFF plays the PS2's original pictures without touching your files: turn it on again and the mods are back.", false, vTexMods, SOR_COUNT(vTexMods), ""},
        {"RESHADE", "Colour and picture filters made with ReShade. In the game F1 opens its menu and F2 switches the effects on and off.", false, vReshade, SOR_COUNT(vReshade), "ReShade by crosire (reshade.me), BSD 3-Clause licence."},
        {"SAVE TEXTURES", "For mod makers: every picture the game shows is saved, so you can draw a new one: the bars, the letters, the weapons, the faces, the walls. Turn it on, play the part you want to change, then MODS > EDIT has those pictures ready. It slows the game down: turn it off to play.", false, vTexDump, SOR_COUNT(vTexDump), ""},
        {"MODS", "Your own mods, and the ones made by others. On the right: choose a kind of picture with the arrows (HUD, weapons, characters, world, effects, menus). EDIT opens a folder with its pictures four times bigger: draw on one, save it with the same name, choose START. REPLACE opens the folder for pictures and packs made by others. ORIGINAL puts yours aside and the game's own come back. Under them, FONT does the same with the game's letters, one font at a time.", false, nullptr, 0, ""},
        {"APPLY", "Save these choices. The game uses them when you choose START.", false, nullptr, 0, ""},
        {"BACK", "Back to the menu. Choices not saved with APPLY are dropped.", false, nullptr, 0, ""},
    };

    // The sections, shown side by side under the title: Q / E, the pad's L1 / R1 or a click change section. Every
    // section ends with APPLY and BACK; APPLY saves the changes of every section.
    struct Section
    {
        const char *name;
        const Row *rows;
        int count;
    };
    const Section kSections[] = {{"GRAPHICS", kGraphics, ROW_COUNT}, {"OPTIONS", kOptions, OPT_COUNT}, {"CONTROLS", kControls, CTL_COUNT}, {"DEBUG", kDebug, DBG_COUNT}, {"SPEED TESTS", kSpeed, SPD_COUNT}, {"MODS", kMods, MOD_COUNT}};
    constexpr int kTabs = SOR_COUNT(kSections), kMaxRows = 16;
    constexpr int kModsTab = 5; // MODS: shown alone, from the menu's MODS; SETTINGS shows the five before it
    const int kScales[] = {1, 2, 3, 4, 6, 8};

    const Color kTitle{245, 238, 225, 255};
    const Color kGold{201, 162, 92, 255};
    const Color kRowOn{255, 250, 240, 255};
    const Color kRowOff{200, 190, 175, 170};
    const Color kGrey{120, 112, 100, 150};
    const Color kText{225, 215, 200, 235};
    const Color kDim{170, 160, 145, 200};

    // ---- the look: the settings_ keys of start-screen.ini (percent of the window: x of its width, y and sizes of
    // its height) ----
    struct Look
    {
        Color top{24, 10, 8, 255}, bottom{5, 4, 4, 255};
        float opacity = 94.0f;
        std::string title = "SETTINGS";
        float titleY = 8.0f, titleSize = 6.5f, sectionY = 14.5f, sectionSize = 3.0f;
        float line = 0.2f, lineY = 18.5f, lineMargin = 4.0f;
        float splitX = 52.0f, splitBottom = 90.0f;
        float listX = 7.0f, listY = 23.0f, listBottom = 90.0f, rowSize = 3.0f, rowGap = 5.4f, barPad = 1.5f;
        float rightPad = 3.5f, pictureY = 23.0f, pictureH = 30.0f;
        float textSize = 2.3f, textGap = 1.35f;
        float hintY = 95.5f, hintSize = 1.9f;
    };

    const char *const kLookIni =
        "\n"
        "; ---- SETTINGS: the settings page ----\n"
        "; Its background: the menu's picture under a veil, red green blue from 0 to 255 at the top and at the bottom,\n"
        "; and how solid the veil is (100 = the picture does not show through).\n"
        "settings_color_top = 24 10 8\n"
        "settings_color_bottom = 5 4 4\n"
        "settings_opacity = 94\n"
        "; The title and, under it, the section's name: where (y) and how big.\n"
        "settings_title = SETTINGS\n"
        "settings_title_y = 8\n"
        "settings_title_size = 6.5\n"
        "settings_section_y = 14.5\n"
        "settings_section_size = 3\n"
        "; The gold lines: their thickness, where the line under the title is (y), and how far from the window's sides\n"
        "; it stops (x).\n"
        "settings_line = 0.2\n"
        "settings_line_y = 18.5\n"
        "settings_line_margin = 4\n"
        "; The line down the middle: where it stands (x) and where it ends at the bottom (y).\n"
        "settings_split_x = 52\n"
        "settings_split_bottom = 90\n"
        "; The list on the left: its left edge (x), its top and bottom (y), the size of the words and the room between\n"
        "; rows. More rows than fit: the list scrolls.\n"
        "settings_list_x = 7\n"
        "settings_list_y = 23\n"
        "settings_list_bottom = 90\n"
        "settings_row_size = 3\n"
        "settings_row_gap = 5.4\n"
        "; How far the chosen row's bar reaches past the words, at both ends (x).\n"
        "settings_bar_pad = 1.5\n"
        "; On the right: the room after the middle line (x), the picture's top (y) and its height (it keeps a 16:9\n"
        "; shape and stays inside the column).\n"
        "settings_right_pad = 3.5\n"
        "settings_picture_y = 23\n"
        "settings_picture_h = 30\n"
        "; The words under the picture: their size, and the room from one line to the next (1 = lines touching).\n"
        "settings_text_size = 2.3\n"
        "settings_text_gap = 1.35\n"
        "; The line of keys at the bottom: where (y) and how big.\n"
        "settings_hint_y = 95.5\n"
        "settings_hint_size = 1.9\n";

    Look g_look;

    // ---- files ----

    std::string trim(const std::string &s)
    {
        size_t a = 0, b = s.size();
        while (a < b && (s[a] == ' ' || s[a] == '\t'))
            ++a;
        while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n'))
            --b;
        return s.substr(a, b - a);
    }

    // "24 10 8" (or "24, 10, 8"): red green blue from 0 to 255.
    Color colour(const std::string &v, Color fallback)
    {
        std::string t = v;
        std::replace(t.begin(), t.end(), ',', ' ');
        int r = 0, g = 0, b = 0;
        if (std::sscanf(t.c_str(), "%d %d %d", &r, &g, &b) != 3)
            return fallback;
        return Color{static_cast<unsigned char>(std::clamp(r, 0, 255)), static_cast<unsigned char>(std::clamp(g, 0, 255)),
                     static_cast<unsigned char>(std::clamp(b, 0, 255)), 255};
    }

    // A text file's lines, without their line ends. An empty list when it is missing.
    std::vector<std::string> readLines(const std::string &path)
    {
        std::vector<std::string> out;
        FILE *f = std::fopen(path.c_str(), "rb");
        if (!f)
            return out;
        std::string cur;
        for (int c; (c = std::fgetc(f)) != EOF;)
        {
            if (c == '\n')
            {
                if (!cur.empty() && cur.back() == '\r')
                    cur.pop_back();
                out.push_back(cur);
                cur.clear();
            }
            else
                cur += static_cast<char>(c);
        }
        if (!cur.empty())
        {
            if (cur.back() == '\r')
                cur.pop_back();
            out.push_back(cur);
        }
        std::fclose(f);
        return out;
    }

    // Written as the launcher writes its files (C# File.WriteAllLines): every line ends with CR LF.
    bool writeLines(const std::string &path, const std::vector<std::string> &lines)
    {
        FILE *f = std::fopen(path.c_str(), "wb");
        if (!f)
            return false;
        bool ok = true;
        for (const std::string &l : lines)
            ok = ok && std::fwrite(l.data(), 1, l.size(), f) == l.size() && std::fwrite("\r\n", 1, 2, f) == 2;
        return std::fclose(f) == 0 && ok;
    }

    // launcher.ini's value for key ("" when missing), as Launcher.cs ReadIni.
    std::string iniValue(const std::vector<std::string> &lines, const char *key)
    {
        const size_t n = std::strlen(key);
        for (const std::string &l : lines)
            if (l.size() > n && l.compare(0, n, key) == 0 && l[n] == '=')
                return trim(l.substr(n + 1));
        return "";
    }

    std::string gameDir() { return GetApplicationDirectory(); }

    // The launcher's file, or a test run's own (SOR_SETTINGS_TEST).
    std::string launcherIni()
    {
        const char *t = std::getenv("SOR_SETTINGS_TEST");
        return t && *t ? std::string(t) : gameDir() + "launcher.ini";
    }

    // ---- the page's state ----

    // OPTIONS > SAVES: its actions, in the right column.
    enum : int
    {
        SV_COPY, SV_PUTBACK, SV_OLD, SV_PCSX2, SV_OPEN, SV_BACK, SV_COUNT
    };

    // ---- CONTROLS > KEYBOARD and CONTROLLER (12/12/2026): the launcher's mapping page (Launcher.cs page 6) inside this
    // page: the rows become the game's actions and ENTER waits for the new key or button. launcher.ini keeps
    // key_<action>= and pad_<action>= only where they differ from the game's own table, as the launcher; at START they
    // go to the game in SOR_KEYS and SOR_PAD_BUTTONS (pc/sor_tasti.cpp). Names, rules and messages: keep equal to
    // Launcher.cs (MapNames, KeyDefaults, FirstStartIni, PadNames, ScanNames, Refused, CleanKeys, SetKey, SetPad...).
    constexpr int kKeyCount = 25, kPadCount = 16;
    const char *const kMapNames[kKeyCount] = {"cross", "circle", "square", "triangle", "l1", "r1", "l2", "r2", "l3", "r3", "start", "select", "up",
                                              "down", "left", "right", "move_up", "move_down", "move_left", "move_right", "walk", "camera_up",
                                              "camera_down", "camera_left", "camera_right"};
    const char *const kMapItems[kKeyCount] = {"CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "L2", "R2", "L3", "R3", "START", "SELECT", "UP",
                                              "DOWN", "LEFT", "RIGHT", "MOVE UP", "MOVE DOWN", "MOVE LEFT", "MOVE RIGHT", "WALK", "LOOK UP",
                                              "LOOK DOWN", "LOOK LEFT", "LOOK RIGHT"};
    // the game's own keys (pc/sor_tasti.cpp kAzioni): launcher.ini and SOR_KEYS hold only what differs from them
    const char *const kKeyDefaults[kKeyCount] = {"MOUSE_LEFT", "E", "MOUSE_RIGHT", "F", "LEFT_CONTROL", "Q", "C", "SPACE", "V", "X", "ESCAPE", "TAB",
                                                 "1,UP", "2,DOWN", "3,LEFT", "4,RIGHT", "W", "S", "A", "D", "LEFT_SHIFT", "I", "K", "J", "L"};
    // the starting keys a new install gets on top of them (FirstStartIni's key_ lines, sor_disco.cpp kFirstStart): RESET
    const char *const kFirstKeys[][2] = {{"circle", "F"}, {"square", "Q"}, {"triangle", "SPACE"}, {"l1", "E"}, {"r1", "MOUSE_RIGHT"}, {"r2", "LEFT_CONTROL"}};
    const char *const kPadNames[kPadCount] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "LS", "RS", "START", "BACK", "DPAD_UP", "DPAD_DOWN", "DPAD_LEFT", "DPAD_RIGHT"};
    const char *const kPadLabels[kPadCount] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "L STICK", "R STICK", "START", "BACK", "D-PAD UP", "D-PAD DOWN", "D-PAD LEFT", "D-PAD RIGHT"};
    const char *const kPadPlaces[kPadCount] = {"BOTTOM BUTTON", "RIGHT BUTTON", "LEFT BUTTON", "TOP BUTTON", "LEFT BUMPER", "RIGHT BUMPER", "LEFT TRIGGER", "RIGHT TRIGGER",
                                               "PRESS THE LEFT STICK", "PRESS THE RIGHT STICK", "START / MENU BUTTON", "BACK / VIEW BUTTON", "D-PAD", "D-PAD", "D-PAD", "D-PAD"};
    const int kPadButtons[kPadCount] = {GAMEPAD_BUTTON_RIGHT_FACE_DOWN, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT, GAMEPAD_BUTTON_RIGHT_FACE_LEFT, GAMEPAD_BUTTON_RIGHT_FACE_UP,
                                        GAMEPAD_BUTTON_LEFT_TRIGGER_1, GAMEPAD_BUTTON_RIGHT_TRIGGER_1, GAMEPAD_BUTTON_LEFT_TRIGGER_2, GAMEPAD_BUTTON_RIGHT_TRIGGER_2,
                                        GAMEPAD_BUTTON_LEFT_THUMB, GAMEPAD_BUTTON_RIGHT_THUMB, GAMEPAD_BUTTON_MIDDLE_RIGHT, GAMEPAD_BUTTON_MIDDLE_LEFT,
                                        GAMEPAD_BUTTON_LEFT_FACE_UP, GAMEPAD_BUTTON_LEFT_FACE_DOWN, GAMEPAD_BUTTON_LEFT_FACE_LEFT, GAMEPAD_BUTTON_LEFT_FACE_RIGHT};
    const char *const kMouseKeys[] = {"MOUSE_LEFT", "MOUSE_RIGHT", "MOUSE_MIDDLE", "MOUSE_X1", "MOUSE_X2", "WHEEL_UP", "WHEEL_DOWN"};

    // The keys by their place (Launcher.cs ScanNames: the scancode, 0x100 = extended) with raylib's code for that key.
    struct KeyName
    {
        const char *name;
        int scan, code;
    };
    const KeyName kKeyNames[] = {
        {"0", 0x00B, KEY_ZERO}, {"1", 0x002, KEY_ONE}, {"2", 0x003, KEY_TWO}, {"3", 0x004, KEY_THREE}, {"4", 0x005, KEY_FOUR},
        {"5", 0x006, KEY_FIVE}, {"6", 0x007, KEY_SIX}, {"7", 0x008, KEY_SEVEN}, {"8", 0x009, KEY_EIGHT}, {"9", 0x00A, KEY_NINE},
        {"A", 0x01E, KEY_A}, {"B", 0x030, KEY_B}, {"C", 0x02E, KEY_C}, {"D", 0x020, KEY_D}, {"E", 0x012, KEY_E}, {"F", 0x021, KEY_F},
        {"G", 0x022, KEY_G}, {"H", 0x023, KEY_H}, {"I", 0x017, KEY_I}, {"J", 0x024, KEY_J}, {"K", 0x025, KEY_K}, {"L", 0x026, KEY_L},
        {"M", 0x032, KEY_M}, {"N", 0x031, KEY_N}, {"O", 0x018, KEY_O}, {"P", 0x019, KEY_P}, {"Q", 0x010, KEY_Q}, {"R", 0x013, KEY_R},
        {"S", 0x01F, KEY_S}, {"T", 0x014, KEY_T}, {"U", 0x016, KEY_U}, {"V", 0x02F, KEY_V}, {"W", 0x011, KEY_W}, {"X", 0x02D, KEY_X},
        {"Y", 0x015, KEY_Y}, {"Z", 0x02C, KEY_Z},
        {"APOSTROPHE", 0x028, KEY_APOSTROPHE}, {"BACKSLASH", 0x02B, KEY_BACKSLASH}, {"COMMA", 0x033, KEY_COMMA}, {"EQUAL", 0x00D, KEY_EQUAL},
        {"GRAVE", 0x029, KEY_GRAVE}, {"LEFT_BRACKET", 0x01A, KEY_LEFT_BRACKET}, {"MINUS", 0x00C, KEY_MINUS}, {"PERIOD", 0x034, KEY_PERIOD},
        {"RIGHT_BRACKET", 0x01B, KEY_RIGHT_BRACKET}, {"SEMICOLON", 0x027, KEY_SEMICOLON}, {"SLASH", 0x035, KEY_SLASH}, {"WORLD_2", 0x056, 162},
        {"BACKSPACE", 0x00E, KEY_BACKSPACE}, {"DELETE", 0x153, KEY_DELETE}, {"END", 0x14F, KEY_END}, {"ENTER", 0x01C, KEY_ENTER},
        {"ESCAPE", 0x001, KEY_ESCAPE}, {"HOME", 0x147, KEY_HOME}, {"INSERT", 0x152, KEY_INSERT}, {"MENU", 0x15D, KEY_KB_MENU},
        {"PAGE_DOWN", 0x151, KEY_PAGE_DOWN}, {"PAGE_UP", 0x149, KEY_PAGE_UP}, {"PAUSE", 0x045, KEY_PAUSE}, {"SPACE", 0x039, KEY_SPACE},
        {"TAB", 0x00F, KEY_TAB}, {"CAPS_LOCK", 0x03A, KEY_CAPS_LOCK}, {"NUM_LOCK", 0x145, KEY_NUM_LOCK}, {"SCROLL_LOCK", 0x046, KEY_SCROLL_LOCK},
        {"F1", 0x03B, KEY_F1}, {"F2", 0x03C, KEY_F2}, {"F3", 0x03D, KEY_F3}, {"F4", 0x03E, KEY_F4}, {"F5", 0x03F, KEY_F5}, {"F6", 0x040, KEY_F6},
        {"F7", 0x041, KEY_F7}, {"F8", 0x042, KEY_F8}, {"F9", 0x043, KEY_F9}, {"F10", 0x044, KEY_F10}, {"F11", 0x057, KEY_F11}, {"F12", 0x058, KEY_F12},
        {"LEFT_ALT", 0x038, KEY_LEFT_ALT}, {"LEFT_CONTROL", 0x01D, KEY_LEFT_CONTROL}, {"LEFT_SHIFT", 0x02A, KEY_LEFT_SHIFT},
        {"LEFT_SUPER", 0x15B, KEY_LEFT_SUPER}, {"PRINT_SCREEN", 0x137, KEY_PRINT_SCREEN}, {"RIGHT_ALT", 0x138, KEY_RIGHT_ALT},
        {"RIGHT_CONTROL", 0x11D, KEY_RIGHT_CONTROL}, {"RIGHT_SHIFT", 0x036, KEY_RIGHT_SHIFT}, {"RIGHT_SUPER", 0x15C, KEY_RIGHT_SUPER},
        {"DOWN", 0x150, KEY_DOWN}, {"LEFT", 0x14B, KEY_LEFT}, {"RIGHT", 0x14D, KEY_RIGHT}, {"UP", 0x148, KEY_UP},
        {"KP_0", 0x052, KEY_KP_0}, {"KP_1", 0x04F, KEY_KP_1}, {"KP_2", 0x050, KEY_KP_2}, {"KP_3", 0x051, KEY_KP_3}, {"KP_4", 0x04B, KEY_KP_4},
        {"KP_5", 0x04C, KEY_KP_5}, {"KP_6", 0x04D, KEY_KP_6}, {"KP_7", 0x047, KEY_KP_7}, {"KP_8", 0x048, KEY_KP_8}, {"KP_9", 0x049, KEY_KP_9},
        {"KP_ADD", 0x04E, KEY_KP_ADD}, {"KP_DECIMAL", 0x053, KEY_KP_DECIMAL}, {"KP_DIVIDE", 0x135, KEY_KP_DIVIDE}, {"KP_ENTER", 0x11C, KEY_KP_ENTER},
        {"KP_EQUAL", 0x059, KEY_KP_EQUAL}, {"KP_MULTIPLY", 0x037, KEY_KP_MULTIPLY}, {"KP_SUBTRACT", 0x04A, KEY_KP_SUBTRACT}};
    // How a key is written on the page (Launcher.cs KeyWords)
    const char *const kKeyWords[][2] = {
        {"SPACE", "SPACE"}, {"ESCAPE", "ESC"}, {"ENTER", "ENTER"}, {"TAB", "TAB"}, {"BACKSPACE", "BACKSPACE"}, {"INSERT", "INSERT"},
        {"DELETE", "DELETE"}, {"RIGHT", "ARROW RIGHT"}, {"LEFT", "ARROW LEFT"}, {"DOWN", "ARROW DOWN"}, {"UP", "ARROW UP"},
        {"PAGE_UP", "PAGE UP"}, {"PAGE_DOWN", "PAGE DOWN"}, {"HOME", "HOME"}, {"END", "END"}, {"SCROLL_LOCK", "SCROLL LOCK"},
        {"LEFT_SHIFT", "LEFT SHIFT"}, {"RIGHT_SHIFT", "RIGHT SHIFT"}, {"LEFT_CONTROL", "LEFT CTRL"}, {"RIGHT_CONTROL", "RIGHT CTRL"},
        {"LEFT_ALT", "ALT"}, {"RIGHT_ALT", "ALT GR"}, {"LEFT_SUPER", "WINDOWS"}, {"RIGHT_SUPER", "WINDOWS"}, {"MENU", "MENU KEY"},
        {"CAPS_LOCK", "CAPS LOCK"}, {"NUM_LOCK", "NUM LOCK"}, {"PAUSE", "PAUSE"}, {"PRINT_SCREEN", "PRINT SCREEN"},
        {"KP_DECIMAL", "NUM ."}, {"KP_DIVIDE", "NUM /"}, {"KP_MULTIPLY", "NUM *"}, {"KP_SUBTRACT", "NUM -"}, {"KP_ADD", "NUM +"},
        {"KP_ENTER", "NUM ENTER"}, {"KP_EQUAL", "NUM ="},
        {"MOUSE_LEFT", "LEFT CLICK"}, {"MOUSE_RIGHT", "RIGHT CLICK"}, {"MOUSE_MIDDLE", "MIDDLE CLICK"}, {"MOUSE_X1", "MOUSE BACK"},
        {"MOUSE_X2", "MOUSE FORWARD"}, {"WHEEL_UP", "WHEEL UP"}, {"WHEEL_DOWN", "WHEEL DOWN"}};

    const KeyName *keyByName(const std::string &n)
    {
        for (const KeyName &k : kKeyNames)
            if (n == k.name)
                return &k;
        return nullptr;
    }
    const KeyName *keyByCode(int c)
    {
        for (const KeyName &k : kKeyNames)
            if (c == k.code)
                return &k;
        return nullptr;
    }
    bool isMouseKey(const std::string &n)
    {
        for (const char *m : kMouseKeys)
            if (n == m)
                return true;
        return false;
    }
    std::string upperAscii(std::string s)
    {
        for (char &c : s)
            if (c >= 'a' && c <= 'z')
                c = static_cast<char>(c - 'a' + 'A');
        return s;
    }
    int padIndex(const std::string &p)
    {
        for (int i = 0; i < kPadCount; ++i)
            if (p == kPadNames[i])
                return i;
        return -1;
    }
    // Why the game cannot take a key, "" if it can (Launcher.cs Refused; " - " where the launcher has its dot).
    std::string refusedKey(const std::string &n)
    {
        if (n == "F1" || n == "F2")
            return n + " IS FOR RESHADE - PRESS ANOTHER KEY";
        if (n == "F3")
            return n + " IS A TEST TOOL - PRESS ANOTHER KEY";
        if (n == "F6")
            return "F6 TURNS THE FPS COUNTER ON AND OFF - PRESS ANOTHER KEY";
        if (n == "F4" || n == "F5")
            return n + " IS THE QUICK SAVE - PRESS ANOTHER KEY";
        if (n == "F10")
            return "F10 IS THE ACTOR LIST - PRESS ANOTHER KEY";
        if (n == "F7")
            return "F7 IS THE WIREFRAME VIEW - PRESS ANOTHER KEY";
        if (n == "F8")
            return "F8 IS THE FREE CAMERA - PRESS ANOTHER KEY";
        if (n == "F9")
            return "F9 IS THE BLACK BOX - PRESS ANOTHER KEY";
        if (n == "F11")
            return "F11 IS FULL SCREEN - PRESS ANOTHER KEY";
        if (n == "F12")
            return "F12 IS THE PHOTO KEY - PRESS ANOTHER KEY";
        if (n == "LEFT_ALT" || n == "RIGHT_ALT")
            return "ALT STAYS FREE FOR ALT+ENTER (FULL SCREEN) - PRESS ANOTHER KEY";
        if (n == "LEFT_SUPER" || n == "RIGHT_SUPER")
            return "THE WINDOWS KEY OPENS THE START MENU - PRESS ANOTHER KEY";
        if (n == "CAPS_LOCK" || n == "NUM_LOCK" || n == "PAUSE" || n == "PRINT_SCREEN")
            return "THE GAME CANNOT HOLD THIS KEY DOWN - PRESS ANOTHER KEY";
        return "";
    }
    bool validKey(const std::string &n) { return (keyByName(n) || isMouseKey(n)) && refusedKey(n).empty(); }
    // A saved key, or the standard one when it is empty or one the game would refuse (Launcher.cs CleanKeys: one key per
    // action, the first one; NONE = the action has no key).
    std::string cleanKeys(const std::string &s, const char *standard)
    {
        size_t a = 0;
        while (a <= s.size())
        {
            size_t b = s.find(',', a);
            if (b == std::string::npos)
                b = s.size();
            const std::string k = upperAscii(trim(s.substr(a, b - a)));
            a = b + 1;
            if (k.empty())
                continue;
            if (k == "NONE")
                return k;
            return validKey(k) ? k : std::string(standard);
        }
        return standard;
    }
    std::string keyStartOf(int i)
    {
        for (const auto &f : kFirstKeys)
            if (std::strcmp(f[0], kMapNames[i]) == 0)
                return cleanKeys(f[1], kKeyDefaults[i]);
        return kKeyDefaults[i];
    }
    std::string keyLabel(const std::string &n)
    {
        if (n == "NONE")
            return "NONE";
        for (const auto &w : kKeyWords)
            if (n == w[0])
                return w[1];
        if (n.rfind("KP_", 0) == 0)
            return "NUM " + n.substr(3);
        if (n.size() >= 2 && n.size() <= 3 && n[0] == 'F' && n[1] >= '0' && n[1] <= '9')
            return n;
        if (const KeyName *k = keyByName(n); k && k->scan < 0x100)
        {   // the character on this keyboard's key (Windows' own table); the name for letters outside plain ASCII, which
            // the page's font does not have
            const unsigned ch = sorCarattereTasto(k->scan);
            if (ch > 32 && ch < 127)
                return std::string(1, static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch));
        }
        std::string out = n;
        std::replace(out.begin(), out.end(), '_', ' ');
        return out;
    }
    std::string keysLabel(const std::string &list)
    {
        std::string out;
        size_t a = 0;
        for (;;)
        {
            const size_t b = list.find(',', a);
            out += (a == 0 ? std::string() : std::string(" / ")) + keyLabel(list.substr(a, b == std::string::npos ? std::string::npos : b - a));
            if (b == std::string::npos)
                return out;
            a = b + 1;
        }
    }
    std::string padLabel(const std::string &p)
    {
        const int i = padIndex(p);
        return i >= 0 ? std::string(kPadLabels[i]) : p;
    }

    struct State
    {
        int tab = 0;                     // the section shown (index into kSections)
        int value[kTabs][kMaxRows] = {}; // the value shown on each row (index into its values)
        int saved[kTabs][kMaxRows] = {}; // the value in the files when the page opened, or after APPLY
        bool cardDll = true;             // sor-gs.dll beside the game: without it RENDERER stays PROCESSOR (as the launcher)
        int selected = 0;
        int first = 0;                   // the first row in view
        float glow[32] = {};             // the selection bar fading in and out, as in the menu (32: KEYBOARD has 28 rows)
        bool stickY = false, stickX = false;
        Vector2 lastMouse{-1.0f, -1.0f};
        const char *message = nullptr; // shown on the line at the bottom until messageUntil
        double messageUntil = 0.0;
        bool inSaves = false;  // OPTIONS > SAVES: the choosing is in its list on the right
        bool inMods = false;   // MODS > MODS: the choosing is in its column on the right
        int modFocus = 0;      // 0 the kind's picture, 1 its buttons, 2 the font buttons, 3 + i font i
        int catPick = 0, texBtn = 0, fontBtn = 0, fontPick = 0, modArmed = 0; // modArmed: ORIGINAL pressed once (1 kind, 2 font)
        float modScroll = 0.0f;
        int saveRow = 0;       // the action chosen there (SV_*)
        int copies = 0;        // how many copies there are
        int copyPick = 0;      // the copy PUT BACK shows, 0 = the newest
        int armed = -1;        // PUT BACK pressed once on this copy: the second press puts it back
        std::string armedText; // the warning shown while armed, or a note
        float saveGlow[SV_COUNT] = {};
        int map = 0;           // CONTROLS > KEYBOARD (1) or CONTROLLER (2) open: the rows are the game's actions
        int capture = -1;      // the action waiting for its new key or button
        int dupAction = -1;    // the last key or button refused as already used: pressed again, the two swap
        std::string dupName;
        std::string keys[kKeyCount], savedKeys[kKeyCount], pads[kPadCount], savedPads[kPadCount];
        std::string mapMessage; // the page's last message (message points here)
        double wheelLast = -1.0; // a scroll that set a key: its next notches (closer than 0.35 s) do nothing
        bool wheelUsed = false;
    };
    State g_state;
    bool g_modsPage = false; // the page opened from the menu's MODS: only the MODS section, under the title MODS
    int tabFirst() { return g_modsPage ? kModsTab : 0; }
    int tabEnd() { return g_modsPage ? kTabs : kModsTab; }

    const Section &sec(const State &s) { return kSections[s.tab]; }
    int mapCount(const State &s) { return s.map == 2 ? kPadCount : kKeyCount; }
    // CONTROLS > KEYBOARD / CONTROLLER open: the actions, then RESET, APPLY and BACK
    int rowCount(const State &s) { return s.map ? mapCount(s) + 3 : sec(s).count; }
    int applyRow(const State &s) { return rowCount(s) - 2; }
    int backRow(const State &s) { return rowCount(s) - 1; }
    const char *rowName(const State &s, int r)
    {
        if (!s.map)
            return sec(s).rows[r].name;
        const int n = mapCount(s);
        return r < n ? kMapItems[r] : r == n ? "RESET" : r == n + 1 ? "APPLY" : "BACK";
    }

    bool gpuOf(const State &s) { return s.value[0][ROW_RENDERER] < 3; }

    bool greyed(const State &s, int r)
    {
        if (s.map)
            return false;
        if (s.tab != 0)
            return sec(s).rows[r].needsCard && !gpuOf(s);
        if (r == ROW_RENDERER)
            return !s.cardDll;
        return kGraphics[r].needsCard && !gpuOf(s);
    }

    bool changed(const State &s)
    {
        for (int t = 0; t < kTabs; ++t)
            for (int r = 0; r < kSections[t].count - 2; ++r)
                if (s.value[t][r] != s.saved[t][r])
                    return true;
        return false;
    }

    void logState(const char *what, const State &s)
    {
        std::printf("[sor] settings: %s:", what);
        for (int t = 0; t < kTabs; ++t)
            for (int r = 0; r < kSections[t].count - 2; ++r)
                if (kSections[t].rows[r].count)
                    std::printf(" %s %s,", kSections[t].rows[r].name, kSections[t].rows[r].values[s.value[t][r]].label);
        std::printf("\n");
        std::fflush(stdout);
    }

    std::string gameIni() { return gameDir() + "settings.ini"; }

    // A volume in the game's settings.ini, as Launcher.cs ReadGameVol: 0 to 10, 3 when missing or wrong.
    int gameVolume(const std::vector<std::string> &game, const char *key)
    {
        const std::string v = iniValue(game, key);
        char *end = nullptr;
        const long x = std::strtol(v.c_str(), &end, 10);
        return (v.empty() || *end || x < 0 || x > 10) ? 3 : static_cast<int>(x);
    }

    // launcher.ini (and the game's settings.ini for the volumes) read with the launcher's own defaults and rules (Launcher.cs, the Saved... properties): DirectX 12,
    // 4X, HIGH, FXAA, 16:9, 60 FPS, VSYNC ON, OSD OFF, CLEAN, +30%; 21:9 only with the video card.
    void loadMap(State &s);

    void load(State &s)
    {
        const std::vector<std::string> lines = readLines(launcherIni());
        auto get = [&](const char *k) { return iniValue(lines, k); };
        auto num = [&](const char *k, int fallback, std::initializer_list<int> allowed)
        {
            const std::string v = get(k);
            char *end = nullptr;
            const long x = std::strtol(v.c_str(), &end, 10);
            if (v.empty() || *end)
                return fallback;
            for (int a : allowed)
                if (a == x)
                    return a;
            return fallback;
        };
        s.cardDll = FileExists((gameDir() + "sor-gs.dll").c_str());
        const bool gpu = s.cardDll && get("graphics") != "cpu";
        const int api = num("api", 2, {1, 2, 3});
        const int scale = num("scale", 6, {1, 2, 3, 4, 6, 8});
        const std::string screen = get("screen");
        int wide = screen == "4:3" ? 0 : (screen == "21:9" || screen == "32:9") ? 2 : 1;
        if (wide >= 2 && !gpu)
            wide = 1;
        const bool vignette = get("vignette") == "1";
        const std::string np = get("nopost");
        const bool nopost = np == "1" || (np != "0" && !vignette);
        const int fov = num("fov", 130, {100, 110, 120, 130});
        s.value[0][ROW_RENDERER] = gpu ? api - 1 : 3;
        s.value[0][ROW_RESOLUTION] = static_cast<int>(std::find(std::begin(kScales), std::end(kScales), scale) - std::begin(kScales));
        s.value[0][ROW_SHARPNESS] = num("sharpness", 2, {0, 1, 2});
        s.value[0][ROW_ANTIALIASING] = get("antialiasing") != "off" ? 0 : 1;
        s.value[0][ROW_SCREEN] = wide;
        s.value[0][ROW_FRAMERATE] = get("framerate") != "50" ? 0 : 1;
        s.value[0][ROW_VSYNC] = get("vsync") != "0" ? 0 : 1;
        s.value[0][ROW_OSD] = get("osd") == "1" ? 1 : 0;
        s.value[0][ROW_POST] = nopost ? 0 : vignette ? 2 : 1;
        s.value[0][ROW_FOV] = (fov - 100) / 10;
        const std::string display = get("display");
        s.value[1][OPT_DISPLAY] = (display == "fullscreen" || display == "full") ? 1 : 0;
        const std::vector<std::string> game = readLines(gameIni());
        s.value[1][OPT_MUSIC] = gameVolume(game, "bgm");
        s.value[1][OPT_EFFECTS] = gameVolume(game, "se");
        s.value[1][OPT_SMOOTH] = get("smoothaudio") != "0" ? 0 : 1;
        s.value[2][CTL_BUTTONS] = get("swap") == "1" ? 1 : 0;
        s.value[2][CTL_CAMERA] = get("camera") == "mixed" ? 1 : get("camera") == "original" ? 2 : 0;
        s.value[2][CTL_VERTICAL] = get("invert_y") == "1" ? 1 : 0;
        s.value[2][CTL_HORIZONTAL] = get("invert_x") == "1" ? 1 : 0;
        s.value[2][CTL_MOUSE_LOOK] = get("mouse_look") != "0" ? 0 : 1;
        s.value[2][CTL_MOUSE_SPEED] = num("mouse_speed", 5, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}) - 1;
        s.value[2][CTL_MOUSE_Y] = get("mouse_invert_y") == "1" ? 1 : 0;
        {
            // TOGGLE: one of the ten buttons, OFF when missing or anything else (the author, 25/12/2026; L2 until 2.9.5).
            const std::string t = get("toggle");
            s.value[2][CTL_TOGGLE] = 0;
            for (int i = 1; i < SOR_COUNT(vToggle); ++i)
                if (t == std::string(vToggle[i].keys).substr(7))
                    s.value[2][CTL_TOGGLE] = i;
        }
        s.value[2][CTL_VIBRATION] = get("vibration") != "0" ? 0 : 1;
        s.value[2][CTL_HIT_MARKER] = get("hit_marker") != "0" ? 0 : 1;
        {
            const std::string vu = get("vu1engine"); // PCSX2 unless nostro or confronto (Launcher.cs SavedVu1)
            s.value[4][SPD_VU1] = vu == "nostro" ? 0 : vu == "confronto" ? 2 : 1;
        }
        s.value[4][SPD_TIMINGS] = get("timings") == "1" ? 1 : 0;
        s.value[4][SPD_UPFIX] = num("upscalefix", 11, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
        for (int r = 0; r < DBG_APPLY; ++r) // DEBUG: on only when its key is 1 (as Launcher.cs SavedDbg)
            s.value[3][r] = get(std::string(kDebug[r].values[1].keys).substr(0, std::string(kDebug[r].values[1].keys).find('=')).c_str()) == "1" ? 1 : 0;
        s.value[kModsTab][MOD_TEXTURES] = get("mods") != "0" ? 0 : 1;   // on unless turned off (Launcher.cs SavedMods)
        s.value[kModsTab][MOD_RESHADE] = get("reshade") == "1" ? 0 : 1; // on only when 1 (SavedReshade)
        s.value[kModsTab][MOD_DUMP] = get("texdump") == "1" ? 1 : 0;   // off unless 1 (SavedTexDump)
        loadMap(s); // KEYBOARD and CONTROLLER (Launcher.cs SavedKey, SavedPadButton)
        std::memcpy(s.saved, s.value, sizeof s.value);
    }

    // key=value put into a file's lines: the line with that key replaced, or added (at the top when front).
    void putKey(std::vector<std::string> &lines, const std::string &pair, bool front)
    {
        const std::string prefix = pair.substr(0, pair.find('=') + 1);
        bool found = false;
        for (std::string &l : lines)
            if (l.compare(0, prefix.size(), prefix) == 0)
            {
                l = pair;
                found = true;
            }
        if (!found)
            lines.insert(front ? lines.begin() : lines.end(), pair);
    }

    // APPLY: the keys of the rows that changed, in every section, written into launcher.ini (every other line
    // kept); the volumes and video= into the game's settings.ini as Launcher.cs WriteGameVols and WriteGameVideo (the
    // game's saved 50/60 wins over SOR_60HZ).
    bool save(State &s)
    {
        const std::string path = launcherIni();
        std::vector<std::string> lines = readLines(path);
        std::vector<std::string> game = readLines(gameIni());
        for (int t = 0; t < kTabs; ++t)
            for (int r = 0; r < kSections[t].count - 2; ++r)
            {
                if (s.value[t][r] == s.saved[t][r] || !kSections[t].rows[r].count)
                    continue;
                const std::string keys = kSections[t].rows[r].values[s.value[t][r]].keys;
                size_t a = 0;
                while (a < keys.size())
                {
                    size_t b = keys.find(' ', a);
                    if (b == std::string::npos)
                        b = keys.size();
                    const std::string pair = keys.substr(a, b - a);
                    a = b + 1;
                    if (pair.size() > 1 && pair[0] == '@' && pair.find('=') != std::string::npos)
                        putKey(game, pair.substr(1), false);
                    else if (!pair.empty() && pair.find('=') != std::string::npos)
                        putKey(lines, pair, false);
                }
            }
        if (!writeLines(path, lines))
        {
            std::printf("[sor] settings: launcher.ini NOT saved (the folder may be read-only)\n");
            std::fflush(stdout);
            return false;
        }
        if (!std::getenv("SOR_SETTINGS_TEST"))
        {
            putKey(game, s.value[0][ROW_FRAMERATE] == 0 ? "video=60" : "video=50", true);
            if (!writeLines(gameIni(), game))
                std::printf("[sor] settings: settings.ini NOT saved\n");
        }
        std::memcpy(s.saved, s.value, sizeof s.value);
        logState("saved", s);
        return true;
    }

    // ---- the KEYBOARD / CONTROLLER rows' work (Launcher.cs OpenMap, StartCapture, SetKey, SetPad, CyclePad, ChooseMap):
    // keep equal ----

    void loadMap(State &s)
    {
        const std::vector<std::string> lines = readLines(launcherIni());
        for (int i = 0; i < kKeyCount; ++i)
            s.keys[i] = s.savedKeys[i] = cleanKeys(iniValue(lines, (std::string("key_") + kMapNames[i]).c_str()), kKeyDefaults[i]);
        for (int i = 0; i < kPadCount; ++i)
        {
            const std::string p = upperAscii(iniValue(lines, (std::string("pad_") + kMapNames[i]).c_str()));
            s.pads[i] = s.savedPads[i] = (p == "NONE" || padIndex(p) >= 0) ? p : std::string(kPadNames[i]);
        }
    }

    void mapSay(State &s, const std::string &m, double seconds = 6.0)
    {
        s.mapMessage = m;
        s.message = s.mapMessage.c_str();
        s.messageUntil = IsWindowReady() ? GetTime() + seconds : 0.0;
    }

    bool mapChanged(const State &s)
    {
        if (s.map == 2)
        {
            for (int i = 0; i < kPadCount; ++i)
                if (s.pads[i] != s.savedPads[i])
                    return true;
            return false;
        }
        for (int i = 0; i < kKeyCount; ++i)
            if (s.keys[i] != s.savedKeys[i])
                return true;
        return false;
    }

    bool mapStandard(const State &s)
    {
        if (s.map == 2)
        {
            for (int i = 0; i < kPadCount; ++i)
                if (s.pads[i] != kPadNames[i])
                    return false;
            return true;
        }
        for (int i = 0; i < kKeyCount; ++i)
            if (s.keys[i] != keyStartOf(i))
                return false;
        return true;
    }

    std::string mapValueLabel(const State &s, int a) { return s.map == 2 ? padLabel(s.pads[a]) : keysLabel(s.keys[a]); }

    bool padHere() { return IsWindowReady() && IsGamepadAvailable(0); }

    // the controller page names the controller it finds, or says that none is connected
    std::string mapHint(const State &s)
    {
        if (s.map != 2)
            return "CHOOSE A ROW, THEN PRESS THE NEW KEY OR MOUSE BUTTON";
        if (!padHere())
            return "NO CONTROLLER FOUND - CONNECT IT, OR CHANGE THE BUTTONS WITH < >";
        const char *g = GetGamepadName(0);
        std::string n = upperAscii(trim(g ? g : ""));
        if (n.empty())
            n = "CONTROLLER";
        if (n.size() > 30)
            n = trim(n.substr(0, 30));
        return n + " FOUND - CHOOSE A ROW, THEN PRESS THE NEW BUTTON";
    }

    std::string mapDescribe(const State &s, int a)
    {
        if (s.capture == a)
            return s.map == 2 ? "PRESS A BUTTON - ESC CANCELS" : "KEY OR MOUSE BUTTON";
        if (s.map == 2)
        {
            if (s.value[2][CTL_BUTTONS] == 1 && a <= 1)
                return "SWAPPED IN THE GAME (BUTTONS ROW)";
            const int p = padIndex(s.pads[a]);
            return p >= 0 ? kPadPlaces[p] : "";
        }
        if (a >= 12 && a <= 15)
            return "D-PAD: MENUS, AND IT MOVES TOO";
        if (a >= 16 && a <= 19)
            return "LEFT STICK: MOVE";
        if (a == 20)
            return "HOLD TO WALK, NOT RUN";
        if (a >= 21)
            return "RIGHT STICK: CAMERA";
        return s.keys[a] != keyStartOf(a) ? "STANDARD: " + keysLabel(keyStartOf(a)) : "";
    }

    void openMap(State &s, int which)
    {
        s.map = which;
        s.capture = s.dupAction = -1;
        s.dupName.clear();
        loadMap(s);
        s.selected = s.first = 0;
        std::fill(std::begin(s.glow), std::end(s.glow), 0.0f);
        mapSay(s, mapHint(s));
        std::printf("[sor] settings: %s opened\n", which == 2 ? "CONTROLLER" : "KEYBOARD");
        std::fflush(stdout);
    }

    void closeMap(State &s, const std::string &why)
    {
        const int was = s.map;
        s.map = 0;
        s.capture = s.dupAction = -1;
        s.selected = was == 2 ? CTL_CONTROLLER : CTL_KEYBOARD;
        s.first = 0;
        std::fill(std::begin(s.glow), std::end(s.glow), 0.0f);
        if (why.empty())
            s.message = nullptr;
        else
            mapSay(s, why);
        std::printf("[sor] settings: back to CONTROLS%s%s\n", why.empty() ? "" : ": ", why.c_str());
        std::fflush(stdout);
    }

    void startCapture(State &s, int a)
    {
        s.capture = a;
        s.dupAction = -1;
        s.dupName.clear();
        if (s.map == 2)
            mapSay(s, padHere() ? std::string("PRESS THE NEW BUTTON FOR ") + kMapItems[a] + " - DELETE CLEARS IT - ESC CANCELS"
                                : std::string("NO CONTROLLER FOUND - CONNECT IT, OR PRESS ESC AND CHOOSE THE BUTTON WITH < >"),
                   1e9);
        else
            mapSay(s, std::string("PRESS A KEY OR MOUSE BUTTON FOR ") + kMapItems[a] + " - DELETE CLEARS IT - BACKSPACE CANCELS", 1e9);
    }

    // DELETE while waiting: the action gets no key / no button (NONE)
    void clearAction(State &s)
    {
        if (s.capture < 0) // only while a row waits (the page calls these only then)
            return;
        const int a = s.capture;
        s.capture = s.dupAction = -1;
        s.dupName.clear();
        if (s.map == 2)
            s.pads[a] = "NONE";
        else
            s.keys[a] = "NONE";
        mapSay(s, std::string(kMapItems[a]) + (s.map == 2 ? " HAS NO BUTTON NOW" : " HAS NO KEY NOW") + " - APPLY TO SAVE");
    }

    void cancelCapture(State &s)
    {
        if (s.capture < 0) // only while a row waits (the page calls these only then)
            return;
        const int a = s.capture;
        s.capture = s.dupAction = -1;
        s.dupName.clear();
        mapSay(s, std::string("NOT CHANGED - ") + kMapItems[a] + " STAYS " + mapValueLabel(s, a));
    }

    bool inList(const std::string &list, const std::string &key)
    {
        size_t a = 0;
        for (;;)
        {
            const size_t b = list.find(',', a);
            if (list.substr(a, b == std::string::npos ? std::string::npos : b - a) == key)
                return true;
            if (b == std::string::npos)
                return false;
            a = b + 1;
        }
    }

    void setKey(State &s, const std::string &name)
    {
        if (s.capture < 0) // only while a row waits (the page calls these only then)
            return;
        const int a = s.capture;
        if (inList(s.keys[a], name))
        {
            s.capture = s.dupAction = -1;
            s.dupName.clear();
            if (s.keys[a] != name)
            {
                s.keys[a] = name;
                mapSay(s, std::string(kMapItems[a]) + " IS NOW ONLY " + keyLabel(name) + " - APPLY TO SAVE");
            }
            else
                mapSay(s, std::string(kMapItems[a]) + " IS ALREADY " + keyLabel(name));
            return;
        }
        int other = -1;
        for (int j = 0; j < kKeyCount; ++j)
            if (j != a && inList(s.keys[j], name))
            {
                other = j;
                break;
            }
        if (other >= 0 && !(s.dupAction == other && s.dupName == name))
        {   // already used: say by what; the same key again swaps the two
            s.dupAction = other;
            s.dupName = name;
            mapSay(s, keyLabel(name) + " IS ALREADY USED BY " + kMapItems[other] + " - PRESS ANOTHER KEY, OR " + keyLabel(name) + " AGAIN TO SWAP", 1e9);
            return;
        }
        s.capture = s.dupAction = -1;
        s.dupName.clear();
        if (other >= 0)
        {
            std::swap(s.keys[other], s.keys[a]);
            mapSay(s, std::string("SWAPPED - ") + kMapItems[a] + " IS NOW " + keysLabel(s.keys[a]) + ", " + kMapItems[other] + " IS " + keysLabel(s.keys[other]));
        }
        else
        {
            s.keys[a] = name;
            mapSay(s, std::string(kMapItems[a]) + " IS NOW " + keyLabel(name) + " - APPLY TO SAVE");
        }
    }

    // A key pressed while a KEYBOARD row waits (Launcher.cs CaptureKey, after its own checks): refused, or set.
    void captureKey(State &s, const std::string &name)
    {
        const std::string why = refusedKey(name);
        if (!why.empty())
        {
            mapSay(s, why, 1e9);
            return;
        }
        setKey(s, name);
    }

    void setPad(State &s, const std::string &p)
    {
        if (s.capture < 0) // only while a row waits (the page calls these only then)
            return;
        const int a = s.capture;
        if (s.pads[a] == p)
        {
            s.capture = s.dupAction = -1;
            s.dupName.clear();
            mapSay(s, std::string(kMapItems[a]) + " IS ALREADY " + padLabel(p));
            return;
        }
        int other = -1;
        for (int j = 0; j < kPadCount; ++j)
            if (s.pads[j] == p)
            {
                other = j;
                break;
            }
        if (other >= 0 && !(s.dupAction == other && s.dupName == p))
        {
            s.dupAction = other;
            s.dupName = p;
            mapSay(s, padLabel(p) + " IS ALREADY USED BY " + kMapItems[other] + " - PRESS ANOTHER BUTTON, OR " + padLabel(p) + " AGAIN TO SWAP", 1e9);
            return;
        }
        s.capture = s.dupAction = -1;
        s.dupName.clear();
        if (other >= 0)
        {
            s.pads[other] = s.pads[a];
            s.pads[a] = p;
            mapSay(s, std::string("SWAPPED - ") + kMapItems[a] + " IS NOW " + padLabel(p) + ", " + kMapItems[other] + " IS " + padLabel(s.pads[other]));
        }
        else
        {
            s.pads[a] = p;
            mapSay(s, std::string(kMapItems[a]) + " IS NOW " + padLabel(p) + " - APPLY TO SAVE");
        }
    }

    // LEFT / RIGHT on a controller row: the next button; the row that had it takes this row's old one (every button stays in use)
    void cyclePad(State &s, int a, int d)
    {
        const std::string p = kPadNames[((padIndex(s.pads[a]) + d) % kPadCount + kPadCount) % kPadCount];
        int other = -1;
        for (int j = 0; j < kPadCount; ++j)
            if (s.pads[j] == p)
            {
                other = j;
                break;
            }
        if (other >= 0 && other != a)
        {
            s.pads[other] = s.pads[a];
            mapSay(s, std::string(kMapItems[a]) + " IS NOW " + padLabel(p) + " - " + kMapItems[other] + " TOOK " + padLabel(s.pads[other]));
        }
        else
            mapSay(s, std::string(kMapItems[a]) + " IS NOW " + padLabel(p));
        s.pads[a] = p;
        s.dupAction = -1;
        s.dupName.clear();
    }

    // APPLY: key_ / pad_ lines only where they differ from the game's own table (Launcher.cs WriteIni null = removed).
    bool saveMap(State &s)
    {
        const std::string path = launcherIni();
        std::vector<std::string> lines = readLines(path);
        const bool pad = s.map == 2;
        for (int i = 0; i < (pad ? kPadCount : kKeyCount); ++i)
        {   // as the launcher's WriteIni, so both write the same file: the old line (and any empty line) out, the new one
            // at the end
            const std::string key = std::string(pad ? "pad_" : "key_") + kMapNames[i] + "=";
            const std::string &v = pad ? s.pads[i] : s.keys[i];
            lines.erase(std::remove_if(lines.begin(), lines.end(),
                                       [&](const std::string &l) { return l.compare(0, key.size(), key) == 0 || trim(l).empty(); }),
                        lines.end());
            if (v != (pad ? kPadNames[i] : kKeyDefaults[i]))
                lines.push_back(key + v);
        }
        if (!writeLines(path, lines))
            return false;
        for (int i = 0; i < kKeyCount; ++i)
            if (!pad)
                s.savedKeys[i] = s.keys[i];
        for (int i = 0; i < kPadCount; ++i)
            if (pad)
                s.savedPads[i] = s.pads[i];
        std::printf("[sor] settings: %s saved\n", pad ? "CONTROLLER" : "KEYBOARD");
        std::fflush(stdout);
        return true;
    }

    // ENTER or a click on a row: an action waits for its key; RESET, APPLY, BACK.
    void chooseMap(State &s, int row)
    {
        const int n = mapCount(s);
        const bool pad = s.map == 2;
        if (row < n)
        {
            startCapture(s, row);
            return;
        }
        if (row == n)
        {   // RESET: the standard keys (the starting keys) or buttons, saved only by APPLY
            const bool was = mapStandard(s);
            for (int i = 0; i < kKeyCount; ++i)
                if (!pad)
                    s.keys[i] = keyStartOf(i);
            for (int i = 0; i < kPadCount; ++i)
                if (pad)
                    s.pads[i] = kPadNames[i];
            s.dupAction = -1;
            s.dupName.clear();
            mapSay(s, was ? std::string("THESE ARE ALREADY THE STANDARD ") + (pad ? "BUTTONS" : "KEYS")
                          : std::string("STANDARD ") + (pad ? "BUTTONS" : "KEYS") + " BACK - APPLY TO SAVE THEM");
            return;
        }
        if (row == n + 1 && mapChanged(s))
        {
            if (!saveMap(s))
            {
                mapSay(s, "COULD NOT SAVE THE SETTINGS - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS");
                return;
            }
            closeMap(s, std::string(pad ? "CONTROLLER" : "KEYBOARD") + " SAVED - USED WHEN YOU CHOOSE START");
            return;
        }
        closeMap(s, row == n + 2 && mapChanged(s) ? std::string("NOT SAVED - THE ") + (pad ? "BUTTONS" : "KEYS") + " STAY AS THEY WERE" : std::string());
    }

    // left / right on a row of the section shown (d = -1 or 1).
    void step(State &s, int r, int d)
    {
        const Row &row = sec(s).rows[r];
        if (!row.count || greyed(s, r) || d == 0)
            return;
        int &v = s.value[s.tab][r];
        const int n = (s.tab == 0 && r == ROW_SCREEN && !gpuOf(s)) ? 2 : row.count; // 21:9 only with the video card, as the launcher
        v = ((std::min(v, n - 1) + d) % n + n) % n;
        if (s.tab == 0 && r == ROW_RENDERER && !gpuOf(s) && s.value[0][ROW_SCREEN] == 2)
            s.value[0][ROW_SCREEN] = 1;
        std::printf("[sor] settings: %s %s\n", row.name, row.values[v].label);
        std::fflush(stdout);
    }

    // ---- where things are ----

    struct Layout
    {
        float rowGap = 1.0f, rowSize = 1.0f, listTop = 0.0f, listBottom = 0.0f;
        float x0 = 0.0f, x1 = 0.0f, inset = 0.0f; // the bar's ends, and the words' distance from them
        int visible = 1;                          // how many rows fit
        float colX0 = 0.0f, colX1 = 0.0f;         // the right column
        Rectangle picture{};
    };

    Layout layout(float w, float h)
    {
        const Look &k = g_look;
        Layout L;
        L.rowGap = std::max(1.0f, h * k.rowGap / 100.0f);
        L.rowSize = std::max(1.0f, h * k.rowSize / 100.0f);
        L.listTop = h * k.listY / 100.0f;
        L.listBottom = std::max(L.listTop + L.rowGap, h * k.listBottom / 100.0f);
        L.visible = std::max(1, static_cast<int>(std::floor((L.listBottom - L.listTop) / L.rowGap + 0.001f)));
        L.x0 = w * (k.listX - k.barPad) / 100.0f;
        L.x1 = w * (k.splitX - k.barPad) / 100.0f;
        L.inset = w * k.barPad / 100.0f;
        L.colX0 = w * (k.splitX + k.rightPad) / 100.0f;
        L.colX1 = std::max(L.colX0 + 1.0f, w * (100.0f - k.lineMargin) / 100.0f);
        const float cw = L.colX1 - L.colX0;
        float ph = h * k.pictureH / 100.0f, pw = ph * 16.0f / 9.0f;
        if (pw > cw)
        {
            pw = cw;
            ph = pw * 9.0f / 16.0f;
        }
        L.picture = Rectangle{L.colX0 + (cw - pw) * 0.5f, h * k.pictureY / 100.0f, pw, ph};
        return L;
    }

    float rowCentre(const Layout &L, int v) { return L.listTop + L.rowGap * (v + 0.5f); }

    Rectangle rowBox(const Layout &L, int v) { return Rectangle{L.x0, L.listTop + L.rowGap * v, L.x1 - L.x0, L.rowGap}; }

    void keepInView(State &s, int visible)
    {
        if (s.selected < s.first)
            s.first = s.selected;
        if (s.selected >= s.first + visible)
            s.first = s.selected - visible + 1;
        s.first = std::clamp(s.first, 0, std::max(0, rowCount(s) - visible));
    }

    // ---- drawing ----

    Font fontOf(const SorSettingsStyle &st) { return st.font ? *st.font : GetFontDefault(); }

    Vector2 measure(const SorSettingsStyle &st, const char *t, float size, float spacing)
    {
        return MeasureTextEx(fontOf(st), t, size, spacing);
    }

    // Words with a dark copy under them, as the menu writes them.
    void text(const SorSettingsStyle &st, const char *t, Vector2 at, float size, float spacing, Color c)
    {
        const Font f = fontOf(st);
        const float off = std::max(1.0f, size * 0.035f);
        DrawTextEx(f, t, Vector2{at.x + off, at.y + off}, size, spacing, Color{0, 0, 0, static_cast<unsigned char>(c.a * 0.7f)});
        DrawTextEx(f, t, at, size, spacing, c);
    }

    // The same words in the titles' letters (column: the big letters of the start screen).
    SorSettingsStyle titles(const SorSettingsStyle &st)
    {
        SorSettingsStyle t = st;
        if (st.titleFont)
            t.font = st.titleFont;
        return t;
    }

    // Words wrapped to maxW from y down; returns the y under the last line. Lines past bottom are left out.
    float paragraph(const SorSettingsStyle &st, const char *t, float x, float y, float maxW, float size, float gap,
                    float bottom, Color c)
    {
        const float spacing = size * 0.02f;
        std::string line;
        auto put = [&](const std::string &l)
        {
            if (y + size <= bottom)
                text(st, l.c_str(), Vector2{x, y}, size, spacing, c);
            y += size * gap;
        };
        for (const char *p = t; *p;)
        {
            while (*p == ' ')
                ++p;
            const char *e = p;
            while (*e && *e != ' ')
                ++e;
            if (e == p)
                break;
            const std::string word(p, e);
            const std::string longer = line.empty() ? word : line + " " + word;
            if (!line.empty() && measure(st, longer.c_str(), size, spacing).x > maxW)
            {
                put(line);
                line = word;
            }
            else
                line = longer;
            p = e;
        }
        if (!line.empty())
            put(line);
        return y;
    }

    // A filled triangle whatever the order of its corners (raylib draws only one winding).
    void tri(Vector2 a, Vector2 b, Vector2 c, Color col)
    {
        if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0.0f)
            std::swap(b, c);
        DrawTriangle(a, b, c, col);
    }

    // The bar's outline moved inwards by d pixels on every side (the slanted ends stay slanted), as in the menu.
    bool insetBar(const Vector2 q[4], float d, Vector2 o[4])
    {
        const float hy = q[1].y - q[0].y;
        if (hy <= 2.0f * d)
            return false;
        const float ll = (q[1].x - q[0].x) / hy, lr = (q[2].x - q[3].x) / hy;
        const float kl = d * std::sqrt(1.0f + ll * ll), kr = d * std::sqrt(1.0f + lr * lr);
        const float y0 = q[0].y + d, y1 = q[1].y - d;
        o[0] = Vector2{q[0].x + ll * d + kl, y0};
        o[1] = Vector2{q[0].x + ll * (y1 - q[0].y) + kl, y1};
        o[2] = Vector2{q[3].x + lr * (y1 - q[3].y) - kr, y1};
        o[3] = Vector2{q[3].x + lr * d - kr, y0};
        return o[3].x > o[0].x && o[2].x > o[1].x;
    }

    // The chosen row's bar, drawn as the menu draws its own (hover_ keys): red see-through, a thin gold frame inside.
    void drawBar(const SorSettingsStyle &st, const Vector2 q[4], float g, float h)
    {
        if (st.column) // no bar: the start screen's ember diamond, and a warm light that fades along the row
        {
            const float y0 = q[0].y, y1 = q[1].y, r = (y1 - y0) * 0.17f * g;
            DrawRectangleGradientH(static_cast<int>(q[0].x), static_cast<int>(y0), static_cast<int>(q[3].x - q[0].x), static_cast<int>(y1 - y0),
                                   Color{217, 178, 106, static_cast<unsigned char>(64 * g)}, Color{217, 178, 106, 0});
            DrawPoly(Vector2{q[0].x, (y0 + y1) * 0.5f}, 4, r, 0.0f, Color{255, 154, 60, static_cast<unsigned char>(255 * g)});
            return;
        }
        const float a = g * std::clamp(st.barOpacity, 0.0f, 100.0f) / 100.0f;
        const Color c{st.bar.r, st.bar.g, st.bar.b, static_cast<unsigned char>(255 * a)};
        const float gap = h * st.barFrameGap / 100.0f, thick = std::max(1.0f, h * st.barFrame / 100.0f);
        Vector2 o[4], n[4];
        const bool framed = st.barFrame > 0.0f && insetBar(q, gap, o) && insetBar(q, gap + thick, n);
        const Vector2 *fill = framed ? n : q;
        tri(fill[0], fill[1], fill[2], c);
        tri(fill[0], fill[2], fill[3], c);
        if (!framed)
            return;
        const Color fc{st.barFrameColor.r, st.barFrameColor.g, st.barFrameColor.b, static_cast<unsigned char>(255 * g)};
        for (int e = 0; e < 4; ++e)
        {
            const int f = (e + 1) % 4;
            tri(o[e], o[f], n[f], fc);
            tri(o[e], n[f], n[e], fc);
        }
    }

    // What the row's value reads: with the arrows when it can change.
    std::string valueText(const State &s, int r)
    {
        if (s.map)
        {
            if (r >= mapCount(s))
                return "";
            if (s.capture == r)
                return s.map == 2 ? "PRESS A BUTTON" : "PRESS A KEY";
            return s.map == 2 ? std::string("<  ") + padLabel(s.pads[r]) + "  >" : keysLabel(s.keys[r]);
        }
        if (s.tab == 2 && (r == CTL_KEYBOARD || r == CTL_CONTROLLER))
        {   // how many differ from the standard ones (Launcher.cs CountChanged)
            int n = 0;
            if (r == CTL_KEYBOARD)
            {
                for (int i = 0; i < kKeyCount; ++i)
                    if (s.savedKeys[i] != keyStartOf(i))
                        ++n;
                return n == 0 ? std::string("THE STANDARD KEYS") : n == 1 ? std::string("1 KEY CHANGED") : std::to_string(n) + " KEYS CHANGED";
            }
            for (int i = 0; i < kPadCount; ++i)
                if (s.savedPads[i] != kPadNames[i])
                    ++n;
            return n == 0 ? std::string("THE STANDARD BUTTONS") : n == 1 ? std::string("1 BUTTON CHANGED") : std::to_string(n) + " BUTTONS CHANGED";
        }
        const Row &row = sec(s).rows[r];
        if (!row.count)
            return "";
        const char *label = row.values[std::clamp(s.value[s.tab][r], 0, row.count - 1)].label;
        if (greyed(s, r))
            return label;
        return std::string("<  ") + label + "  >";
    }

    // ---- OPTIONS > SAVES: its actions in the right column, where the other rows show their picture and words ----

    const char *const kSaveNames[SV_COUNT] = {"COPY NOW", "PUT BACK", "FROM AN OLD FOLDER", "FROM PCSX2", "OPEN THE FOLDER", "BACK"};

    float saveGap(const Layout &L) { return L.rowGap * 1.7f; }

    Rectangle saveBox(const Layout &L, int i)
    {
        return Rectangle{L.colX0 - L.inset, L.picture.y + saveGap(L) * i, L.colX1 - L.colX0 + L.inset, saveGap(L)};
    }

    std::string saveValue(const State &s, int i)
    {
        if (i != SV_PUTBACK)
            return "";
        if (s.copies == 0)
            return "NONE YET";
        const std::string when = sorSalviQuando(s.copyPick);
        return s.copies > 1 ? "<  " + when + "  >" : when;
    }

    std::string saveAbout(const State &s, int i)
    {
        if (i == SV_COPY)
            return "A COPY OF YOUR SAVES, NOW";
        if (i == SV_PUTBACK)
            return s.copies == 0 ? "A COPY IS MADE AT EVERY START"
                                 : sorSalviCosa(s.copyPick) + " - " + std::to_string(s.copyPick + 1) + " OF " + std::to_string(s.copies);
        if (i == SV_OLD)
            return "CHOOSE THE OLD VERSION'S FOLDER";
        if (i == SV_PCSX2)
            return "THE NEWEST SAVE ON YOUR PCSX2 CARDS";
        if (i == SV_OPEN)
            return "saves-backup - 10 COPIES PER DISC";
        return "BACK TO OPTIONS";
    }

    void drawSaves(const SorSettingsStyle &st, const State &s, const Layout &L, float h)
    {
        const float gap = saveGap(L), size = L.rowSize, small = L.rowSize * 0.6f;
        for (int i = 0; i < SV_COUNT; ++i)
        {
            const Rectangle b = saveBox(L, i);
            const float yc = b.y + gap * 0.5f;
            const float g = s.inSaves ? std::clamp(s.saveGlow[i], 0.0f, 1.0f) : 0.0f;
            if (g > 0.004f)
            {
                const float half = gap * 0.42f, d0 = st.lean * -half, d1 = st.lean * half;
                const Vector2 q[4] = {Vector2{b.x + d0, yc - half}, Vector2{b.x + d1, yc + half},
                                      Vector2{b.x + b.width + d1, yc + half}, Vector2{b.x + b.width + d0, yc - half}};
                drawBar(st, q, g, h);
            }
            const bool on = s.inSaves && i == s.saveRow;
            const bool grey = i == SV_PUTBACK && s.copies == 0;
            const Color c = grey ? kGrey : on ? kRowOn : s.inSaves ? kRowOff : kDim;
            const Vector2 m = measure(st, kSaveNames[i], size, size * 0.12f);
            const float top = yc - (m.y + small * 1.15f) * 0.5f;
            text(st, kSaveNames[i], Vector2{L.colX0, top}, size, size * 0.12f, c);
            const std::string about = saveAbout(s, i);
            text(st, about.c_str(), Vector2{L.colX0, top + m.y + small * 0.15f}, small, small * 0.12f, kDim);
            const std::string vt = saveValue(s, i);
            if (!vt.empty())
            {
                const float vs = size * 0.9f;
                const Vector2 vm = measure(st, vt.c_str(), vs, vs * 0.12f);
                text(st, vt.c_str(), Vector2{L.colX1 - L.inset - vm.x, top + (m.y - vm.y) * 0.5f}, vs, vs * 0.12f,
                     grey ? kGrey : on ? kGold : c);
            }
        }
    }

    // ---- MODS > MODS: the column on the right (his design of 15/12/2026): a picture of the chosen kind between two
    // arrows, EDIT / REPLACE / ORIGINAL under it; then FONT with EDIT / ORIGINAL and the list of the fonts, always open.
    // The column scrolls with the wheel. ----

    const char *const kTexButtons[3] = {"EDIT", "REPLACE", "ORIGINAL"};
    const char *const kFontButtons[2] = {"EDIT", "ORIGINAL"};
    const char *const kTexAbout[3] = {
        "Opens a folder with these pictures four times bigger. Draw on one in Photopea, GIMP or Paint, save it with the same name, choose START: it is in the game.",
        "Opens the folder for pictures and packs made by others: put them there, named as the game's pictures, then choose START.",
        "Your pictures of this kind and the packs in its folder are put aside (nothing is deleted): the game's own pictures come back."};
    const char *const kFontAbout[2] = {
        "Opens the font's folder: every letter is its own picture, the PS2's own beside it in original. Draw on one, save it, choose START.",
        "The font's letters back as they were before your changes; your drawings are put aside."};

    std::vector<std::string> g_fonts;
    bool g_fontsRead = false;
    // The right column's picture of a row: resources/settings/<row>-<value>.png, else <row>.png ("field-of-view-30.png",
    // "osd.png"). No file: no box, and the words take its place. One picture in memory at a time.
    Texture2D g_rowPicture{};
    std::string g_rowPictureKey;

    std::string pictureName(const char *s)
    {
        std::string out;
        for (; *s; ++s)
            if (std::isalnum(static_cast<unsigned char>(*s)))
                out += static_cast<char>(std::tolower(static_cast<unsigned char>(*s)));
            else if (!out.empty() && out.back() != '-')
                out += '-';
        while (!out.empty() && out.back() == '-')
            out.pop_back();
        return out;
    }

    const Texture2D *rowPicture(const char *row, const char *value)
    {
        const std::string name = pictureName(row), key = name + "-" + pictureName(value);
        if (key != g_rowPictureKey)
        {
            if (g_rowPicture.id)
                UnloadTexture(g_rowPicture);
            g_rowPicture = Texture2D{};
            g_rowPictureKey = key;
            for (const std::string &file : {key, name})
            {
                const std::string path = std::string(GetApplicationDirectory()) + "resources/settings/" + file + ".png";
                if (!FileExists(path.c_str()))
                    continue;
                g_rowPicture = LoadTexture(path.c_str());
                if (g_rowPicture.id)
                {
                    SetTextureFilter(g_rowPicture, TEXTURE_FILTER_BILINEAR);
                    break;
                }
            }
        }
        return g_rowPicture.id ? &g_rowPicture : nullptr;
    }

    // Whole inside its box, never stretched, with the gold frame.
    void drawRowPicture(const SorSettingsStyle &st, const Texture2D &tex, Rectangle box, float thin)
    {
        const float tw = static_cast<float>(tex.width), th = static_cast<float>(tex.height);
        const float f = std::min(box.width / tw, box.height / th);
        const Rectangle d{box.x + (box.width - tw * f) * 0.5f, box.y + (box.height - th * f) * 0.5f, tw * f, th * f};
        DrawRectangleRec(box, Color{8, 5, 4, 215});
        DrawTexturePro(tex, Rectangle{0, 0, tw, th}, d, Vector2{0, 0}, 0.0f, WHITE);
        DrawRectangleLinesEx(box, thin, st.line);
    }

    Texture2D g_preview{};
    int g_previewKind = -1;

    void readFonts()
    {
        if (g_fontsRead)
            return;
        g_fonts = sorModsFontElenco();
        g_fontsRead = true;
    }

    std::string fontLabel(const std::string &f)
    {
        static const std::pair<const char *, const char *> names[] = {
            {"menu-small", "MENU LETTERS - SMALL + MEMORY CARD"}, {"menu-big", "MENU LETTERS - BIG"}, {"hud-small", "HUD LETTERS - SMALL"},
            {"hud-medium-1", "HUD LETTERS - MEDIUM 1"}, {"hud-medium-2", "HUD LETTERS - MEDIUM 2"}, {"hud-large", "HUD LETTERS - LARGE"},
            {"hud-numbers-big", "HUD NUMBERS - BIG"}, {"hud-numbers-small", "HUD NUMBERS - SMALL"}, {"hud-words", "HUD WORDS"}};
        for (const auto &n : names)
            if (f.rfind(n.first, 0) == 0)
                return n.second;
        std::string o = f;
        for (char &c : o)
            c = c == '-' ? ' ' : static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return o;
    }

    struct ModsGeom
    {
        Rectangle arrowL{}, arrowR{}, pic{}, tex[3]{}, font[2]{};
        std::vector<Rectangle> fonts;
        float top = 0, bottom = 0, height = 0, ts = 0;
        float titleY = 0, nameY = 0, aboutY = 0, fontTitleY = 0, fontAboutY = 0;
    };

    ModsGeom modsGeom(const State &s, const Layout &L, float h, int nFonts)
    {
        const Look &k = g_look;
        ModsGeom g;
        g.top = L.picture.y;
        g.bottom = h * k.splitBottom / 100.0f;
        const float x0 = L.colX0, x1 = L.colX1 - L.inset, cw = std::max(1.0f, x1 - x0);
        const float ts = h * k.textSize / 100.0f;
        g.ts = ts;
        float y = g.top - s.modScroll;
        const float start = y;
        g.titleY = y;
        y += ts * 1.8f;
        const float aw = ts * 1.4f;
        const float pw = std::min(cw - aw * 2.0f - ts * 1.2f, (g.bottom - g.top) * 0.38f * 16.0f / 9.0f), ph = pw * 9.0f / 16.0f;
        const float px = x0 + (cw - pw) * 0.5f;
        g.pic = Rectangle{px, y, pw, ph};
        g.arrowL = Rectangle{px - aw - ts * 0.5f, y + ph * 0.5f - aw, aw, aw * 2.0f};
        g.arrowR = Rectangle{px + pw + ts * 0.5f, y + ph * 0.5f - aw, aw, aw * 2.0f};
        y += ph + ts * 0.5f;
        g.nameY = y;
        y += ts * 1.7f;
        const float bh = ts * 2.1f, bgap = ts * 0.6f, bw = (cw - bgap * 2.0f) / 3.0f;
        for (int i = 0; i < 3; ++i)
            g.tex[i] = Rectangle{x0 + i * (bw + bgap), y, bw, bh};
        y += bh + ts * 0.6f;
        g.aboutY = y;
        y += ts * 1.35f * 3.0f + ts * 1.2f;
        g.fontTitleY = y;
        const float fbw = cw * 0.29f;
        g.font[1] = Rectangle{x1 - fbw, y - ts * 0.35f, fbw, bh};
        g.font[0] = Rectangle{x1 - fbw * 2.0f - bgap, y - ts * 0.35f, fbw, bh};
        y += bh + ts * 0.4f;
        g.fontAboutY = y;
        y += ts * 1.35f * 2.0f + ts * 0.6f;
        const float rh = ts * 1.9f;
        for (int i = 0; i < nFonts; ++i)
            g.fonts.push_back(Rectangle{x0 - L.inset * 0.5f, y + i * rh, cw + L.inset * 0.5f, rh});
        y += rh * std::max(nFonts, 1) + ts;
        g.height = y - start;
        return g;
    }

    float modsMaxScroll(const ModsGeom &g) { return std::max(0.0f, g.height - (g.bottom - g.top)); }

    // the chosen item's top and bottom, to scroll it into view
    void modsKeepInView(State &s, const ModsGeom &g)
    {
        Rectangle r = g.pic;
        if (s.modFocus == 1)
            r = g.tex[0];
        else if (s.modFocus == 2)
            r = g.font[0];
        else if (s.modFocus >= 3 && s.modFocus - 3 < static_cast<int>(g.fonts.size()))
            r = g.fonts[s.modFocus - 3];
        float top = r.y, bottom = r.y + r.height;
        if (s.modFocus == 0)
            top = g.titleY;
        if (s.modFocus == 1 || s.modFocus == 2)
            bottom += g.ts * 3.0f; // its words under it
        if (top < g.top)
            s.modScroll -= g.top - top;
        else if (bottom > g.bottom)
            s.modScroll += bottom - g.bottom;
        s.modScroll = std::clamp(s.modScroll, 0.0f, modsMaxScroll(g) + 0.0f);
    }

    void modsButton(const SorSettingsStyle &st, Rectangle b, const char *name, bool chosen, bool focus, float ts)
    {
        const float thin = std::max(1.0f, ts * 0.08f);
        DrawRectangleRec(b, chosen && focus ? (st.column ? Color{104, 72, 30, 235} : Color{70, 28, 18, 235}) : st.column ? Color{12, 7, 5, 170} : chosen ? Color{45, 20, 14, 220} : Color{14, 8, 6, 200});
        DrawRectangleLinesEx(b, thin, chosen && focus ? kGold : st.line);
        const float size = ts * 1.05f;
        const Vector2 m = measure(st, name, size, size * 0.12f);
        text(st, name, Vector2{b.x + (b.width - m.x) * 0.5f, b.y + (b.height - m.y) * 0.5f}, size, size * 0.12f,
             chosen ? kRowOn : kRowOff);
    }

    void drawMods(const SorSettingsStyle &st, const State &s, const Layout &L, float h)
    {
        readFonts();
        const int nf = static_cast<int>(g_fonts.size());
        { // the scroll kept inside the column (a shorter list, a new window size)
            State &m = const_cast<State &>(s);
            m.modScroll = std::clamp(m.modScroll, 0.0f, modsMaxScroll(modsGeom(s, L, h, nf)));
        }
        const ModsGeom g = modsGeom(s, L, h, nf);
        const float ts = g.ts, x0 = L.colX0, x1 = L.colX1 - L.inset, cw = x1 - x0;
        const bool in = s.inMods;
        BeginScissorMode(static_cast<int>(L.colX0 - L.inset), static_cast<int>(g.top), static_cast<int>(L.colX1 - L.colX0 + L.inset),
                         static_cast<int>(g.bottom - g.top));

        text(titles(st), "TEXTURES", Vector2{x0, g.titleY}, ts * 1.2f, ts * 1.2f * 0.12f, kGold);
        // the kind's picture
        if (g_previewKind != s.catPick)
        {
            if (g_preview.id)
                UnloadTexture(g_preview);
            g_preview = Texture2D{};
            const std::string p = sorModsAnteprima(s.catPick);
            if (!p.empty())
                g_preview = LoadTexture(p.c_str());
            g_previewKind = s.catPick;
        }
        const float thin = std::max(1.0f, h * 0.0018f);
        DrawRectangleRec(g.pic, Color{8, 5, 4, 215});
        if (g_preview.id)
        {
            const float tw = static_cast<float>(g_preview.width), th = static_cast<float>(g_preview.height);
            const float f = std::min(g.pic.width * 0.92f / tw, g.pic.height * 0.92f / th);
            const Rectangle d{g.pic.x + (g.pic.width - tw * f) * 0.5f, g.pic.y + (g.pic.height - th * f) * 0.5f, tw * f, th * f};
            DrawTexturePro(g_preview, Rectangle{0, 0, tw, th}, d, Vector2{0, 0}, 0.0f, WHITE);
        }
        else
        {
            const char *none = "NO PICTURE YET - SAVE TEXTURES ON, THEN PLAY";
            float ns = ts * 0.8f;
            Vector2 m = measure(st, none, ns, ns * 0.12f);
            if (m.x > g.pic.width * 0.92f) // inside its frame
            {
                ns *= g.pic.width * 0.92f / m.x;
                m = measure(st, none, ns, ns * 0.12f);
            }
            text(st, none, Vector2{g.pic.x + (g.pic.width - m.x) * 0.5f, g.pic.y + (g.pic.height - m.y) * 0.5f}, ns, ns * 0.12f, kDim);
        }
        DrawRectangleLinesEx(g.pic, thin, in && s.modFocus == 0 ? kGold : st.line);
        const Color ac = in && s.modFocus == 0 ? kGold : kRowOff;
        {
            const Rectangle a = g.arrowL, b = g.arrowR;
            tri(Vector2{a.x, a.y + a.height * 0.5f}, Vector2{a.x + a.width, a.y}, Vector2{a.x + a.width, a.y + a.height}, ac);
            tri(Vector2{b.x + b.width, b.y + b.height * 0.5f}, Vector2{b.x, b.y}, Vector2{b.x, b.y + b.height}, ac);
        }
        {
            const std::string name = std::string(sorModsTipo(s.catPick)) + "   " + std::to_string(s.catPick + 1) + " / " + std::to_string(sorModsTipi());
            const float ns = ts * 1.1f;
            const Vector2 m = measure(st, name.c_str(), ns, ns * 0.12f);
            text(st, name.c_str(), Vector2{x0 + (cw - m.x) * 0.5f, g.nameY}, ns, ns * 0.12f, in && s.modFocus == 0 ? kRowOn : kText);
        }
        for (int i = 0; i < 3; ++i)
            modsButton(st, g.tex[i], kTexButtons[i], in ? s.texBtn == i : false, in && s.modFocus == 1, ts);
        paragraph(st, kTexAbout[in ? s.texBtn : 0], x0, g.aboutY, cw, ts * 0.85f, 1.3f, 1e9f, kDim);

        // FONT
        text(titles(st), "FONT", Vector2{x0, g.fontTitleY}, ts * 1.2f, ts * 1.2f * 0.12f, kGold);
        for (int i = 0; i < 2; ++i)
            modsButton(st, g.font[i], kFontButtons[i], in ? s.fontBtn == i : false, in && s.modFocus == 2, ts);
        paragraph(st, kFontAbout[in ? s.fontBtn : 0], x0, g.fontAboutY, cw, ts * 0.85f, 1.3f, 1e9f, kDim);
        if (nf == 0)
            paragraph(st, "No letters saved yet: turn on SAVE TEXTURES, play the menus and a fight, then come back.", x0,
                      g.fontAboutY + ts * 1.35f * 2.0f + ts * 0.6f, cw, ts * 0.9f, 1.3f, 1e9f, kText);
        for (int i = 0; i < nf; ++i)
        {
            const Rectangle r = g.fonts[i];
            const bool picked = s.fontPick == i, focus = in && s.modFocus == 3 + i;
            if (focus || picked)
                DrawRectangleRec(r, st.column ? Color{217, 178, 106, static_cast<unsigned char>(focus ? 64 : 28)} : focus ? Color{70, 28, 18, 200} : Color{40, 18, 12, 160});
            if (focus)
                DrawRectangleLinesEx(r, thin, kGold);
            const std::string label = fontLabel(g_fonts[i]);
            const float fs = ts * 0.95f;
            const Vector2 m = measure(st, label.c_str(), fs, fs * 0.12f);
            text(st, label.c_str(), Vector2{x0 + ts * 1.2f, r.y + (r.height - m.y) * 0.5f}, fs, fs * 0.12f, picked ? kRowOn : kRowOff);
            if (picked) // a small gold diamond: the font the buttons work on
            {
                const float cx = x0 + ts * 0.45f, cy = r.y + r.height * 0.5f, d = ts * 0.3f;
                tri(Vector2{cx, cy - d}, Vector2{cx - d, cy}, Vector2{cx + d, cy}, kGold);
                tri(Vector2{cx, cy + d}, Vector2{cx - d, cy}, Vector2{cx + d, cy}, kGold);
            }
        }
        // more under the edge: the last line fades out instead of being cut in half
        const float maxS = modsMaxScroll(g);
        if (s.modScroll < maxS - 1.0f)
        {
            const int fh = static_cast<int>(ts * 2.4f);
            DrawRectangleGradientV(static_cast<int>(L.colX0 - L.inset), static_cast<int>(g.bottom) - fh, static_cast<int>(L.colX1 - L.colX0 + L.inset), fh + 1,
                                   Color{8, 5, 4, 0}, Color{8, 5, 4, 255});
        }
        EndScissorMode();

        // the scroll bar, when the column is taller than its room
        if (maxS > 0.0f)
        {
            const float room = g.bottom - g.top, bx = L.colX1 - L.inset * 0.35f, bwid = std::max(2.0f, h * 0.004f);
            DrawRectangleRec(Rectangle{bx, g.top, bwid, room}, Color{st.line.r, st.line.g, st.line.b, 60});
            const float th = std::max(room * room / (room + maxS), h * 0.04f);
            const float ty = g.top + (room - th) * (s.modScroll / maxS);
            DrawRectangleRec(Rectangle{bx, ty, bwid, th}, kGold);
        }
    }

    void enterMods(State &s)
    {
        s.inMods = true;
        s.modFocus = 0;
        s.modArmed = 0;
        g_fontsRead = false;
        g_previewKind = -1;
        std::printf("[sor] settings: MODS column\n");
        std::fflush(stdout);
    }

    void modsAct(State &s, int what)
    {
        if (what == 1)
        {
            if (s.texBtn == 0)
                sorModsModifica(s.catPick);
            else if (s.texBtn == 1)
                sorModsSostituisci(s.catPick);
            else if (s.modArmed != 1)
            {
                s.modArmed = 1;
                s.armedText = std::string("PRESS ORIGINAL AGAIN: YOUR ") + sorModsTipo(s.catPick) +
                              " PICTURES ARE PUT ASIDE AND THE GAME'S OWN COME BACK";
                return;
            }
            else
                sorModsOriginale(s.catPick);
            s.modArmed = 0;
            g_previewKind = -1;
            return;
        }
        if (g_fonts.empty())
        {
            s.message = "NO LETTERS SAVED YET - TURN ON SAVE TEXTURES AND PLAY";
            s.messageUntil = GetTime() + 5.0;
            return;
        }
        const std::string &f = g_fonts[std::clamp(s.fontPick, 0, static_cast<int>(g_fonts.size()) - 1)];
        if (s.fontBtn == 0)
            sorModsFontModifica(f);
        else if (s.modArmed != 2)
        {
            s.modArmed = 2;
            s.armedText = "PRESS ORIGINAL AGAIN: " + fontLabel(f) + " BACK AS BEFORE YOUR CHANGES";
            return;
        }
        else
            sorModsFontOriginale(f);
        s.modArmed = 0;
    }

    void enterSaves(State &s)
    {
        s.inSaves = true;
        s.saveRow = SV_COPY;
        s.armed = -1;
        s.copies = sorSalviElenco();
        s.copyPick = std::clamp(s.copyPick, 0, std::max(0, s.copies - 1));
        std::fill(std::begin(s.saveGlow), std::end(s.saveGlow), 0.0f);
        std::printf("[sor] settings: SAVES, %d copies\n", s.copies);
        std::fflush(stdout);
    }

    void savesAct(State &s, int act)
    {
        if (act == SV_COPY)
        {
            s.armed = -1;
            sorSalviCopiaOra();
            s.copies = sorSalviElenco();
            s.copyPick = 0;
        }
        else if (act == SV_PUTBACK)
        {
            if (s.copies == 0)
            {
                s.armed = -1;
                s.armedText = "NO COPIES YET - ONE IS MADE AT EVERY START";
                s.message = s.armedText.c_str();
                s.messageUntil = GetTime() + 6.0;
            }
            else if (s.armed != s.copyPick)
            {
                s.armed = s.copyPick;
                s.armedText = "YOUR " + sorSalviDisco(s.copyPick) + " SAVES WILL BE REPLACED - PRESS AGAIN TO PUT THIS COPY BACK";
            }
            else
            {
                s.armed = -1;
                const int at = sorSalviRimetti(s.copyPick);
                s.copies = sorSalviElenco();
                s.copyPick = std::clamp(at, 0, std::max(0, s.copies - 1));
            }
        }
        else if (act == SV_OLD || act == SV_PCSX2)
        {
            s.armed = -1;
            if (act == SV_OLD)
                sorSalviDaVecchia();
            else
                sorSalviDaPcsx2();
            s.copies = sorSalviElenco();
            s.copyPick = 0;
        }
        else if (act == SV_OPEN)
        {
            s.armed = -1;
            sorSalviApri();
        }
    }

    // An action's message on the line at the bottom, for a few seconds; the bars fade in and out in about a tenth of a
    // second, as in the menu.
    void settle(State &s)
    {
        static std::string actionMessage;
        if (sorAzioneMessaggio(actionMessage))
        {
            s.message = actionMessage.c_str();
            s.messageUntil = GetTime() + 6.0;
        }
        static std::string modsMessage;
        if (sorModsMessaggio(modsMessage))
        {
            s.message = modsMessage.c_str();
            s.messageUntil = GetTime() + 6.0;
        }
        const float dt = std::min(GetFrameTime(), 0.1f), k = std::min(1.0f, dt * 14.0f);
        for (int r = 0; r < rowCount(s); ++r)
            s.glow[r] += ((r == s.selected ? 1.0f : 0.0f) - s.glow[r]) * k;
        for (int i = 0; i < SV_COUNT; ++i)
            s.saveGlow[i] += ((s.inSaves && i == s.saveRow ? 1.0f : 0.0f) - s.saveGlow[i]) * k;
    }

    // The section names under the title, side by side and centred: where each one is (for the mouse and the drawing).
    void tabBoxes(const SorSettingsStyle &st, float w, float h, Rectangle out[kTabs])
    {
        const float ss = h * g_look.sectionSize / 100.0f, sp = ss * (st.column ? 0.06f : 0.3f), gap = ss * (st.column ? 1.6f : 3.0f);
        Vector2 m[kTabs];
        float total = gap * (tabEnd() - tabFirst() - 1);
        for (int t = tabFirst(); t < tabEnd(); ++t)
        {
            m[t] = measure(titles(st), kSections[t].name, ss, sp);
            total += m[t].x;
        }
        float x = st.column ? w * g_look.listX / 100.0f : w * 0.5f - total * 0.5f;
        const float y = h * g_look.sectionY / 100.0f;
        for (int t = tabFirst(); t < tabEnd(); ++t)
        {
            out[t] = Rectangle{x, y - m[t].y * 0.5f, m[t].x, m[t].y};
            x += m[t].x + gap;
        }
    }

    void showTab(State &s, int t)
    {
        const int n = tabEnd() - tabFirst();
        s.tab = tabFirst() + ((t - tabFirst()) % n + n) % n;
        s.selected = 0;
        s.first = 0;
        std::fill(std::begin(s.glow), std::end(s.glow), 0.0f);
        std::printf("[sor] settings: section %s\n", kSections[s.tab].name);
        std::fflush(stdout);
    }

    // CONTROLS > KEYBOARD / CONTROLLER: the keys, the mouse and the controller while the rows are the game's actions.
    bool mapInput(const SorSettingsStyle &st, State &s, const Layout &L, int move, int change, bool confirm, bool back)
    {
        const int n = mapCount(s);
        const Vector2 mouse = GetMousePosition();
        const float wheel = GetMouseWheelMove();
        bool wheelFree = wheel != 0.0f;
        if (wheel != 0.0f)
        {   // a scroll that set a key: its next notches (closer than 0.35 s) do nothing (Launcher.cs WheelAssigns)
            const double now = GetTime();
            if (s.wheelUsed && now - s.wheelLast < 0.35)
                wheelFree = false;
            else
                s.wheelUsed = false;
            s.wheelLast = now;
        }
        if (s.capture >= 0)
        {
            if (s.map == 1)
            {   // KEYBOARD: a key, a mouse button or a wheel notch is the new key; DELETE clears it, BACKSPACE cancels
                const int buttons[] = {MOUSE_BUTTON_LEFT, MOUSE_BUTTON_RIGHT, MOUSE_BUTTON_MIDDLE, MOUSE_BUTTON_SIDE, MOUSE_BUTTON_EXTRA};
                for (int i = 0; i < 5 && s.capture >= 0; ++i)
                    if (IsMouseButtonPressed(buttons[i]))
                        setKey(s, kMouseKeys[i]);
                if (s.capture >= 0 && wheelFree)
                {
                    s.wheelUsed = true;
                    setKey(s, wheel > 0.0f ? "WHEEL_UP" : "WHEEL_DOWN");
                }
                const bool alt = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
                for (int k = menuGetKeyPressed(); k != 0 && s.capture >= 0; k = menuGetKeyPressed())
                {
                    if (k == KEY_DELETE)
                        clearAction(s);
                    else if (k == KEY_BACKSPACE)
                        cancelCapture(s);
                    else if (alt && k != KEY_LEFT_ALT && k != KEY_RIGHT_ALT)
                        mapSay(s, k == KEY_ENTER ? "ALT+ENTER IS FULL SCREEN - PRESS ANOTHER KEY" : "ALT STAYS FREE FOR ALT+ENTER (FULL SCREEN) - PRESS THE KEY ALONE", 1e9);
                    else if (const KeyName *kn = keyByCode(k))
                        captureKey(s, kn->name);
                    else
                        mapSay(s, "THE GAME CANNOT READ THIS KEY - PRESS ANOTHER KEY", 1e9);
                }
            }
            else
            {   // CONTROLLER: a button is the new one; DELETE clears it, ESC (or UP, DOWN, a click) cancels
                for (int i = 0; i < kPadCount && s.capture >= 0; ++i)
                    if (IsGamepadButtonPressed(0, kPadButtons[i]))
                        setPad(s, kPadNames[i]);
                for (int k = menuGetKeyPressed(); k != 0 && s.capture >= 0; k = menuGetKeyPressed())
                {
                    if (k == KEY_DELETE)
                        clearAction(s);
                    else if (k == KEY_ESCAPE || k == KEY_UP || k == KEY_DOWN)
                        cancelCapture(s);
                    else
                        mapSay(s, "PRESS A BUTTON ON THE CONTROLLER - ESC CANCELS", 1e9);
                }
                if (s.capture >= 0 && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)))
                    cancelCapture(s);
            }
            settle(s);
            return true;
        }
        // Choosing: pointing chooses (only when the mouse moved), a click acts, the wheel scrolls.
        const bool moved = mouse.x != s.lastMouse.x || mouse.y != s.lastMouse.y;
        s.lastMouse = mouse;
        int under = -1;
        for (int v = 0; v < L.visible && s.first + v < rowCount(s); ++v)
            if (CheckCollisionPointRec(mouse, rowBox(L, v)))
                under = s.first + v;
        if (under >= 0 && moved)
            s.selected = under;
        if (wheelFree)
        {
            s.first = std::clamp(s.first + (wheel > 0.0f ? -1 : 1), 0, std::max(0, rowCount(s) - L.visible));
            s.selected = std::clamp(s.selected, s.first, std::min<int>(rowCount(s), s.first + L.visible) - 1);
        }
        if (move)
        {
            s.selected = (s.selected + move + rowCount(s)) % rowCount(s);
            keepInView(s, L.visible);
        }
        if (change && s.map == 2 && s.selected < n) // LEFT / RIGHT on a controller row: the button before or after
            cyclePad(s, s.selected, change);
        int pick = confirm ? s.selected : -1;
        if (under >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            s.selected = under;
            pick = under;
            if (s.map == 2 && under < n)
            {   // a click on the button's name: the one before (its left half) or after (its right half)
                const std::string vt = valueText(s, under);
                const float size = L.rowSize * 0.9f, vw = measure(st, vt.c_str(), size, size * 0.12f).x, right = L.x1 - L.inset;
                if (mouse.x >= right - vw - L.inset * 0.5f)
                {
                    cyclePad(s, under, mouse.x < right - vw * 0.5f ? -1 : 1);
                    pick = -1;
                }
            }
        }
        if (pick >= 0)
            chooseMap(s, pick);
        else if (back)
            chooseMap(s, n + 2);
        settle(s);
        return true;
    }

    // The right column while the rows are the actions: the action, its key, what it does, how to change it.
    void drawMapColumn(const SorSettingsStyle &st, const State &s, const Layout &L, float h)
    {
        const Look &k = g_look;
        const int n = mapCount(s), r = s.selected;
        const bool pad = s.map == 2;
        const char *name = rowName(s, r);
        const Rectangle P = L.picture;
        const float ts = h * k.textSize / 100.0f, gap = std::max(1.0f, k.textGap);
        const float tx = L.colX0, maxW = L.colX1 - L.colX0, bottom = h * k.splitBottom / 100.0f;
        float y = P.y;
        if (y + ts * 1.2f <= bottom)
            text(titles(st), name, Vector2{tx, y}, ts * 1.2f, ts * 1.2f * (st.column ? 0.06f : 0.12f), kGold);
        y += ts * 1.2f * gap;
        if (r < n)
        {
            y = paragraph(st, pad ? "The controller button for this action. ENTER, then press the new one; LEFT / RIGHT also change it."
                                  : "The key or mouse button for this action. ENTER, then press the new one.",
                          tx, y, maxW, ts, gap, bottom, kText);
            y += ts * 0.5f;
            const std::string now = s.capture == r ? mapDescribe(s, r) : mapValueLabel(s, r);
            if (y + ts <= bottom)
                text(st, now.c_str(), Vector2{tx, y}, ts, ts * 0.12f, kGold);
            y += ts * gap;
            const std::string about = s.capture == r ? std::string() : mapDescribe(s, r);
            if (!about.empty())
                y = paragraph(st, about.c_str(), tx, y, maxW, ts, gap, bottom, kText);
        }
        else
            y = paragraph(st, r == n       ? (pad ? "Back to the standard buttons. APPLY saves them." : "Back to the standard keys, the ones a new game starts with. APPLY saves them.")
                              : r == n + 1 ? (pad ? "Save these buttons. The game uses them when you choose START." : "Save these keys. The game uses them when you choose START.")
                                           : (pad ? "Back to CONTROLS. Buttons not saved with APPLY are dropped." : "Back to CONTROLS. Keys not saved with APPLY are dropped."),
                          tx, y, maxW, ts, gap, bottom, kText);
        y += ts * 0.5f;
        paragraph(st, mapHint(s).c_str(), tx, y, maxW, ts * 0.8f, gap, bottom, kDim);
    }

    // Tests without a window (SOR_KEYS_TEST, from sorSettingsEarly): the KEYBOARD and CONTROLLER rows' work step by step
    // ("keys,cap 1,key Q,key Q,apply"; also pads, pad NAME, clear, cancel, cyc ACTION STEP, reset, back), each step's
    // message in the log, then the game closes. The same steps run through the launcher's own code give the same file.
    void mapTest(const char *steps)
    {
        State &s = g_state;
        load(s);
        s.tab = 2;
        const std::string all = steps;
        size_t a = 0;
        while (a <= all.size())
        {
            size_t b = all.find(',', a);
            if (b == std::string::npos)
                b = all.size();
            const std::string step = trim(all.substr(a, b - a));
            a = b + 1;
            if (step.empty())
                continue;
            const size_t sp = step.find(' ');
            const std::string cmd = step.substr(0, sp), arg = sp == std::string::npos ? std::string() : trim(step.substr(sp + 1));
            const int n = mapCount(s);
            if ((cmd == "key" || cmd == "pad" || cmd == "clear" || cmd == "cancel") && s.capture < 0)
            {   // as on the page: a key or a button counts only while a row waits
                std::printf("[sor] keys test: %s -> (no row waiting)\n", step.c_str());
                std::fflush(stdout);
                continue;
            }
            if (cmd == "keys" || cmd == "pads")
                openMap(s, cmd == "pads" ? 2 : 1);
            else if (cmd == "cap")
                startCapture(s, std::atoi(arg.c_str()));
            else if (cmd == "key")
            {
                if (isMouseKey(arg))
                    setKey(s, arg);
                else if (keyByName(arg))
                    captureKey(s, arg);
                else
                    mapSay(s, "THE GAME CANNOT READ THIS KEY - PRESS ANOTHER KEY", 1e9);
            }
            else if (cmd == "pad")
                setPad(s, arg);
            else if (cmd == "clear")
                clearAction(s);
            else if (cmd == "cancel")
                cancelCapture(s);
            else if (cmd == "cyc")
            {
                int x = 0, d = 0;
                std::sscanf(arg.c_str(), "%d %d", &x, &d);
                cyclePad(s, x, d);
            }
            else if (cmd == "reset")
                chooseMap(s, n);
            else if (cmd == "apply")
                chooseMap(s, n + 1);
            else if (cmd == "back")
                chooseMap(s, n + 2);
            std::printf("[sor] keys test: %s -> %s\n", step.c_str(), s.message ? s.message : "");
            std::fflush(stdout);
        }
        std::_Exit(0);
    }
}

// F6 while playing (ps2xRuntime gs_pcsx2_mirror.cpp sorGpuOsdKey): the OSD as the player left it, osd= in
// launcher.ini (SOR_SETTINGS_TEST's file in tests), so the next start and the GRAPHICS page's OSD row show it too.
// Every other line stays as it is.
bool sorSettingsSaveOsd(bool on)
{
    const std::string path = launcherIni();
    std::vector<std::string> lines = readLines(path);
    putKey(lines, on ? "osd=1" : "osd=0", false);
    const bool ok = writeLines(path, lines);
    std::printf(ok ? "[sor] F6: osd=%d saved in launcher.ini for the next start\n"
                   : "[sor] F6: osd=%d NOT saved in launcher.ini (the folder may be read-only)\n",
                on ? 1 : 0);
    std::fflush(stdout);
    return ok;
}

void sorSettingsReadLook(const char *iniPath)
{
    std::vector<std::string> lines = readLines(iniPath);
    bool has = false;
    for (const std::string &l : lines)
        if (trim(l).rfind("settings_title_y", 0) == 0)
            has = true;
    if (!has && !lines.empty())
    {
        if (FILE *f = std::fopen(iniPath, "a"))
        {
            std::fputs(kLookIni, f);
            std::fclose(f);
            std::printf("[sor] settings: the page's keys (settings_...) added to start-screen.ini\n");
        }
        lines = readLines(iniPath);
    }
    Look k;
    for (std::string l : lines)
    {
        if (const size_t semi = l.find(';'); semi != std::string::npos)
            l.erase(semi);
        const size_t eq = l.find('=');
        if (eq == std::string::npos)
            continue;
        const std::string key = trim(l.substr(0, eq)), v = trim(l.substr(eq + 1));
        if (key.rfind("settings_", 0) != 0)
            continue;
        const std::string n = key.substr(9);
        const float x = static_cast<float>(std::atof(v.c_str()));
        if (n == "color_top") k.top = colour(v, k.top);
        else if (n == "color_bottom") k.bottom = colour(v, k.bottom);
        else if (n == "opacity") k.opacity = x;
        else if (n == "title") k.title = v;
        else if (n == "title_y") k.titleY = x;
        else if (n == "title_size") k.titleSize = x;
        else if (n == "section_y") k.sectionY = x;
        else if (n == "section_size") k.sectionSize = x;
        else if (n == "line") k.line = x;
        else if (n == "line_y") k.lineY = x;
        else if (n == "line_margin") k.lineMargin = x;
        else if (n == "split_x") k.splitX = x;
        else if (n == "split_bottom") k.splitBottom = x;
        else if (n == "list_x") k.listX = x;
        else if (n == "list_y") k.listY = x;
        else if (n == "list_bottom") k.listBottom = x;
        else if (n == "row_size") k.rowSize = x;
        else if (n == "row_gap") k.rowGap = x;
        else if (n == "bar_pad") k.barPad = x;
        else if (n == "right_pad") k.rightPad = x;
        else if (n == "picture_y") k.pictureY = x;
        else if (n == "picture_h") k.pictureH = x;
        else if (n == "text_size") k.textSize = x;
        else if (n == "text_gap") k.textGap = x;
        else if (n == "hint_y") k.hintY = x;
        else if (n == "hint_size") k.hintSize = x;
    }
    g_look = k;
}

static void openPage(bool mods)
{
    g_modsPage = mods;
    State &s = g_state;
    load(s);
    s.tab = tabFirst();
    s.map = 0;
    s.capture = -1;
    if (const char *t = std::getenv("SOR_START_SCREEN_TAB"); t && !mods) // a photo of another section
        s.tab = std::clamp(std::atoi(t), tabFirst(), tabEnd() - 1);
    s.selected = 0;
    s.first = 0;
    std::fill(std::begin(s.glow), std::end(s.glow), 0.0f);
    s.stickX = s.stickY = true; // a stick already pushed when the page opens is not a move
    s.lastMouse = GetMousePosition();
    s.message = nullptr;
    s.inSaves = false;
    s.inMods = false;
    s.modScroll = 0.0f;
    s.modArmed = 0;
    g_fontsRead = false;
    g_previewKind = -1;
    s.armed = -1;
    s.copyPick = 0;
    s.copies = sorSalviElenco();
    if (const char *m = std::getenv("SOR_START_SCREEN_MAP"); m && *m && std::getenv("SOR_START_SCREEN_PHOTO") && !mods)
    {   // a photo of CONTROLS > KEYBOARD (1) or CONTROLLER (2)
        s.tab = 2;
        openMap(s, std::atoi(m) == 2 ? 2 : 1);
    }
    logState("opened", s);
}

void sorSettingsOpen() { openPage(false); }
void sorSettingsOpenMods() { openPage(true); }

void sorSettingsSelect(int row)
{
    State &s = g_state;
    s.selected = std::clamp(row, 0, rowCount(s) - 1);
    std::fill(std::begin(s.glow), std::end(s.glow), 0.0f);
    s.glow[s.selected] = 1.0f;
    if (const char *t = std::getenv("SOR_START_SCREEN_MODS"); t && g_modsPage && s.tab == kModsTab && s.selected == MOD_FOLDER)
    {   // a photo of the MODS column in use: the item chosen (0 picture, 1 its buttons, 2 font buttons, 3+ a font)
        s.inMods = true;
        s.modFocus = std::max(0, std::atoi(t));
        if (s.modFocus >= 3)
        {
            s.fontPick = s.modFocus - 3;
            s.modScroll = 1e6f; // the photo shows the list: scrolled to the end
        }
    }
    if (const char *t = std::getenv("SOR_START_SCREEN_SAVES"); t && s.tab == 1 && s.selected == OPT_SAVES) // a photo of its list in use
    {
        s.inSaves = true;
        s.saveRow = std::clamp(std::atoi(t), 0, SV_COUNT - 1);
        s.saveGlow[s.saveRow] = 1.0f;
    }
}

bool sorSettingsInput(const SorSettingsStyle &st, float w, float h, const char **note)
{
    State &s = g_state;
    *note = nullptr;
    const Layout L = layout(w, h);
    const bool alt = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);

    int move = 0, change = 0;
    if (menuKeyPressed(KEY_UP) || menuKeyPressed(KEY_W) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_UP))
        move = -1;
    if (menuKeyPressed(KEY_DOWN) || menuKeyPressed(KEY_S) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN))
        move = 1;
    if (menuKeyPressed(KEY_LEFT) || menuKeyPressed(KEY_A) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT))
        change = -1;
    if (menuKeyPressed(KEY_RIGHT) || menuKeyPressed(KEY_D) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT))
        change = 1;
    if (IsGamepadAvailable(0)) // the left stick: one step per push (past 0.6, again under 0.3)
    {
        const float sy = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y), sx = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
        if (std::fabs(sy) > 0.6f)
        {
            if (!s.stickY)
                move = sy < 0.0f ? -1 : 1;
            s.stickY = true;
        }
        else if (std::fabs(sy) < 0.3f)
            s.stickY = false;
        if (std::fabs(sx) > 0.6f)
        {
            if (!s.stickX)
                change = sx < 0.0f ? -1 : 1;
            s.stickX = true;
        }
        else if (std::fabs(sx) < 0.3f)
            s.stickX = false;
    }
    const bool confirm = (menuKeyPressed(KEY_ENTER) && !alt) || menuKeyPressed(KEY_KP_ENTER) || menuKeyPressed(KEY_SPACE) ||
                         IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN) ||
                         IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT);
    bool back = menuKeyPressed(KEY_ESCAPE) || menuKeyPressed(KEY_BACKSPACE) ||
                IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
    if (s.map) // CONTROLS > KEYBOARD / CONTROLLER: the rows are the game's actions
        return mapInput(st, s, L, move, change, confirm, back);

    // The sections: Q / E, the pad's L1 / R1, or a click on a section's name.
    int tab = 0;
    if (menuKeyPressed(KEY_Q) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1))
        tab = -1;
    if (menuKeyPressed(KEY_E) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_TRIGGER_1))
        tab = 1;
    if (tab)
    {
        s.inSaves = false;
        showTab(s, s.tab + tab);
        return true;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        Rectangle boxes[kTabs];
        tabBoxes(st, w, h, boxes);
        const Vector2 m = GetMousePosition();
        for (int t = tabFirst(); t < tabEnd(); ++t)
        {
            const Rectangle r{boxes[t].x - h * 0.01f, boxes[t].y - h * 0.01f, boxes[t].width + h * 0.02f, boxes[t].height + h * 0.02f};
            if (CheckCollisionPointRec(m, r))
            {
                if (t != s.tab)
                {
                    s.inSaves = false;
                    showTab(s, t);
                }
                return true;
            }
        }
    }

    // OPTIONS > SAVES: while its list on the right is in use, the keys and the mouse work there.
    if (s.inSaves && !(s.tab == 1 && s.selected == OPT_SAVES))
        s.inSaves = false;
    if (s.inSaves)
    {
        const Vector2 mouse = GetMousePosition();
        const bool moved = mouse.x != s.lastMouse.x || mouse.y != s.lastMouse.y;
        const bool leftClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        int under = -1;
        for (int i = 0; i < SV_COUNT; ++i)
            if (CheckCollisionPointRec(mouse, saveBox(L, i)))
                under = i;
        if (leftClick && under < 0 && mouse.x < L.colX0 - L.inset) // a click on the rows on the left: back to them
            s.inSaves = false;
        else
        {
            s.lastMouse = mouse;
            int act = -1;
            if (under >= 0 && moved && under != s.saveRow)
            {
                s.saveRow = under;
                s.armed = -1;
            }
            if (under >= 0 && leftClick)
            {
                s.saveRow = under;
                act = under;
                const std::string vt = saveValue(s, under); // a click on an arrow of PUT BACK: another copy
                if (under == SV_PUTBACK && vt.rfind("<", 0) == 0)
                {
                    const float vs = L.rowSize * 0.9f, right = L.colX1 - L.inset;
                    const float vx = right - measure(st, vt.c_str(), vs, vs * 0.12f).x;
                    if (mouse.x <= vx + measure(st, "<  ", vs, vs * 0.12f).x)
                    {
                        act = -1;
                        change = -1;
                    }
                    else if (mouse.x >= right - measure(st, "  >", vs, vs * 0.12f).x)
                    {
                        act = -1;
                        change = 1;
                    }
                }
            }
            if (move)
            {
                s.saveRow = (s.saveRow + move + SV_COUNT) % SV_COUNT;
                s.armed = -1;
            }
            if (change && s.saveRow == SV_PUTBACK && s.copies > 0) // RIGHT: an older copy, LEFT: a newer one
            {
                s.copyPick = std::clamp(s.copyPick + change, 0, s.copies - 1);
                s.armed = -1;
            }
            if (confirm && act < 0)
                act = s.saveRow;
            if (back || act == SV_BACK)
            {
                s.inSaves = false;
                s.armed = -1;
            }
            else if (act >= 0)
                savesAct(s, act);
            settle(s);
            return true;
        }
    }

    // MODS > MODS: while its column on the right is in use, the keys, the mouse and the wheel work there.
    if (s.inMods && !(g_modsPage && s.tab == kModsTab && s.selected == MOD_FOLDER))
        s.inMods = false;
    if (s.inMods)
    {
        readFonts();
        const int nf = static_cast<int>(g_fonts.size());
        ModsGeom g = modsGeom(s, L, h, nf);
        const Vector2 mouse = GetMousePosition();
        const bool moved = mouse.x != s.lastMouse.x || mouse.y != s.lastMouse.y;
        const bool leftClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const float wheel = GetMouseWheelMove();
        if (wheel != 0.0f)
            s.modScroll = std::clamp(s.modScroll - wheel * h * 0.06f, 0.0f, modsMaxScroll(g));
        int underF = -1, underB = 0, arrow = 0;
        if (mouse.y >= g.top && mouse.y <= g.bottom)
        {
            if (CheckCollisionPointRec(mouse, g.arrowL))
                underF = 0, arrow = -1;
            else if (CheckCollisionPointRec(mouse, g.arrowR))
                underF = 0, arrow = 1;
            else if (CheckCollisionPointRec(mouse, g.pic))
                underF = 0;
            for (int i = 0; i < 3; ++i)
                if (CheckCollisionPointRec(mouse, g.tex[i]))
                    underF = 1, underB = i;
            for (int i = 0; i < 2; ++i)
                if (CheckCollisionPointRec(mouse, g.font[i]))
                    underF = 2, underB = i;
            for (int i = 0; i < nf; ++i)
                if (CheckCollisionPointRec(mouse, g.fonts[i]))
                    underF = 3 + i;
        }
        if (leftClick && underF < 0 && mouse.x < L.colX0 - L.inset) // a click on the rows on the left: back to them
        {
            s.inMods = false;
            s.modArmed = 0;
        }
        else
        {
            s.lastMouse = mouse;
            int act = -1;
            if (underF >= 0 && moved)
            {
                if (underF != s.modFocus || (underF == 1 && underB != s.texBtn) || (underF == 2 && underB != s.fontBtn))
                    s.modArmed = 0;
                s.modFocus = underF;
                if (underF == 1)
                    s.texBtn = underB;
                else if (underF == 2)
                    s.fontBtn = underB;
                else if (underF >= 3)
                    s.fontPick = underF - 3;
            }
            int turn = 0;
            if (leftClick && underF >= 0)
            {
                s.modFocus = underF;
                if (underF == 0)
                    turn = arrow;
                else if (underF == 1)
                    s.texBtn = underB, act = 1;
                else if (underF == 2)
                    s.fontBtn = underB, act = 2;
                else
                    s.fontPick = underF - 3;
            }
            const int items = 3 + nf;
            if (move)
            {
                s.modFocus = std::clamp(s.modFocus + move, 0, items - 1);
                if (s.modFocus >= 3)
                    s.fontPick = s.modFocus - 3;
                s.modArmed = 0;
                modsKeepInView(s, g);
            }
            turn += change;
            if (turn)
            {
                if (s.modFocus == 0)
                    s.catPick = (s.catPick + turn + sorModsTipi()) % sorModsTipi();
                else if (s.modFocus == 1)
                    s.texBtn = std::clamp(s.texBtn + turn, 0, 2);
                else if (s.modFocus == 2)
                    s.fontBtn = std::clamp(s.fontBtn + turn, 0, 1);
                s.modArmed = 0;
            }
            if (confirm && act < 0)
            {
                if (s.modFocus == 1 || s.modFocus == 2)
                    act = s.modFocus;
                else if (s.modFocus == 0)
                    s.modFocus = 1; // ENTER on the picture: down to its buttons
                else
                    s.modFocus = 2; // ENTER on a font: up to its buttons
                if (act < 0)
                    modsKeepInView(s, g);
            }
            if (back)
            {
                s.inMods = false;
                s.modArmed = 0;
            }
            else if (act > 0)
                modsAct(s, act);
            settle(s);
            return true;
        }
    }

    // The mouse: pointing chooses (only when it moved), a click acts, the wheel scrolls.
    const Vector2 mouse = GetMousePosition();
    const bool moved = mouse.x != s.lastMouse.x || mouse.y != s.lastMouse.y;
    s.lastMouse = mouse;
    int under = -1;
    for (int v = 0; v < L.visible && s.first + v < rowCount(s); ++v)
        if (CheckCollisionPointRec(mouse, rowBox(L, v)))
            under = s.first + v;
    if (under >= 0 && moved)
        s.selected = under;
    int pick = -1, dir = 1;
    const bool leftClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), rightClick = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    if (under >= 0 && (leftClick || (rightClick && sec(s).rows[under].count)))
    {
        s.selected = under;
        pick = under;
        dir = rightClick ? -1 : 1;
        const std::string vt = valueText(s, under); // a click on the arrow before the value: the value before
        if (leftClick && vt.rfind("<", 0) == 0)
        {
            const float size = L.rowSize * 0.9f;
            const float vx = L.x1 - L.inset - measure(st, vt.c_str(), size, size * 0.12f).x;
            if (mouse.x >= vx - L.inset * 0.5f && mouse.x <= vx + measure(st, "<  ", size, size * 0.12f).x)
                dir = -1;
        }
    }
    const float wheel = GetMouseWheelMove();
    if (wheel != 0.0f)
    {
        s.first = std::clamp(s.first + (wheel > 0.0f ? -1 : 1), 0, std::max(0, rowCount(s) - L.visible));
        s.selected = std::clamp(s.selected, s.first, std::min<int>(rowCount(s), s.first + L.visible) - 1);
    }

    if (move)
    {
        s.selected = (s.selected + move + rowCount(s)) % rowCount(s);
        keepInView(s, L.visible);
    }
    if (change)
    {
        if (change > 0 && s.tab == 1 && s.selected == OPT_SAVES) // RIGHT on SAVES: into its list on the right
            enterSaves(s);
        else if (change > 0 && g_modsPage && s.tab == kModsTab && s.selected == MOD_FOLDER) // RIGHT on MODS: into its column
            enterMods(s);
        else if (change > 0 && s.tab == 2 && (s.selected == CTL_KEYBOARD || s.selected == CTL_CONTROLLER)) // RIGHT: into the list
            openMap(s, s.selected == CTL_CONTROLLER ? 2 : 1);
        else
            step(s, s.selected, change);
    }
    if (confirm && pick < 0)
        pick = s.selected;

    if (pick == applyRow(s))
    {
        if (!changed(s))
        {
            std::printf("[sor] settings: APPLY with nothing changed, back to the menu\n");
            std::fflush(stdout);
            return false;
        }
        if (save(s))
        {
            *note = g_modsPage ? "MODS SAVED - USED WHEN YOU CHOOSE START" : "SETTINGS SAVED - USED WHEN YOU CHOOSE START";
            return false;
        }
        s.message = "COULD NOT SAVE THE SETTINGS - THE FOLDER MAY BE READ-ONLY: MOVE THE GAME TO DOCUMENTS";
        s.messageUntil = GetTime() + 4.0;
    }
    else if (pick == backRow(s))
        back = true;
    else if (pick >= 0 && !sec(s).rows[pick].count) // an action
    {
        if (s.tab == 1 && pick == OPT_SAVES)
            enterSaves(s);
        else if (s.tab == 1 && pick == OPT_UPDATES)
            sorAzioneUpdates();
        else if (s.tab == 1 && pick == OPT_REPORT)
            sorAzioneReport();
        else if (s.tab == kModsTab && pick == MOD_FOLDER)
            enterMods(s);
        else if (s.tab == 2 && (pick == CTL_KEYBOARD || pick == CTL_CONTROLLER))
            openMap(s, pick == CTL_CONTROLLER ? 2 : 1);
    }
    else if (pick >= 0)
        step(s, pick, dir);

    if (back)
    {
        if (changed(s))
        {
            *note = g_modsPage ? "NOT SAVED - THE MODS STAY AS THEY WERE" : "NOT SAVED - THE SETTINGS STAY AS THEY WERE";
            logState("back to the menu, NOT saved", s);
        }
        else
        {
            std::printf("[sor] settings: back to the menu\n");
            std::fflush(stdout);
        }
        return false;
    }

    settle(s);
    return true;
}

void sorSettingsDraw(const SorSettingsStyle &st, float w, float h)
{
    State &s = g_state;
    const Look &k = g_look;
    const Layout L = layout(w, h);
    keepInView(s, L.visible);

    // The menu's picture under the dark red veil.
    ClearBackground(Color{12, 10, 8, 255});
    const char *pageName = s.map ? (s.map == 1 ? "KEYBOARD" : "CONTROLLER") :
                           s.tab == 1 && s.selected == OPT_SAVES ? "SAVES" :
                           g_modsPage && s.selected == MOD_FOLDER ? "MODS LIST" : sec(s).name;
    if (st.column)
    {   // the picture shows on the right, behind the words an even dark shade
        sorColumnPicture(st.picture, w, h, st.pictureX, st.pictureY, st.brighten, pageName);
        const int iw = static_cast<int>(w + 1), ih = static_cast<int>(h + 1), mid = static_cast<int>(w * k.splitX / 100.0f);
        DrawRectangleGradientH(0, 0, mid, ih, Color{8, 5, 4, 236}, Color{8, 5, 4, 226});
        DrawRectangleGradientH(mid, 0, iw - mid, ih, Color{8, 5, 4, 226}, Color{8, 5, 4, 150});
    }
    else
        sorMenuPicture(st.picture, w, h, st.pictureX, st.pictureY, pageName);
    const unsigned char veil = static_cast<unsigned char>(255 * std::clamp(k.opacity, 0.0f, 100.0f) / 100.0f);
    if (!st.column)
        DrawRectangleGradientV(0, 0, static_cast<int>(w) + 1, static_cast<int>(h) + 1, Color{k.top.r, k.top.g, k.top.b, veil},
                           Color{k.bottom.r, k.bottom.g, k.bottom.b, veil});

    // The title and the section's name.
    {
        const float size = h * k.titleSize / 100.0f;
        const char *title = s.map == 1 ? "KEYBOARD" : s.map == 2 ? "CONTROLLER" : g_modsPage ? "MODS" : k.title.c_str();
        const SorSettingsStyle big = titles(st);
        const float sp = size * (st.column ? 0.06f : 0.12f);
        const Vector2 m = measure(big, title, size, sp);
        text(big, title, Vector2{st.column ? w * k.listX / 100.0f : w * 0.5f - m.x * 0.5f, h * k.titleY / 100.0f - m.y * 0.5f}, size, sp, kTitle);
        // The sections side by side: the one shown in gold and underlined, the others dim.
        const float ss = h * k.sectionSize / 100.0f;
        Rectangle boxes[kTabs];
        tabBoxes(st, w, h, boxes);
        for (int t = tabFirst(); t < tabEnd() && !g_modsPage && !s.map; ++t) // MODS, KEYBOARD, CONTROLLER: the title says it
        {
            text(big, kSections[t].name, Vector2{boxes[t].x, boxes[t].y}, ss, ss * (st.column ? 0.06f : 0.3f), t == s.tab ? kGold : kDim);
            if (t == s.tab)
                DrawLineEx(Vector2{boxes[t].x, boxes[t].y + boxes[t].height + ss * 0.15f},
                           Vector2{boxes[t].x + boxes[t].width, boxes[t].y + boxes[t].height + ss * 0.15f},
                           std::max(1.0f, ss * 0.06f), kGold);
        }
    }

    // The gold lines: under the title, and down the middle; both stop before the window's edges.
    const float thick = std::max(1.0f, h * k.line / 100.0f);
    const float ly = h * k.lineY / 100.0f, margin = w * k.lineMargin / 100.0f;
    if (!st.column) // column: no lines, only the shade
    DrawLineEx(Vector2{margin, ly}, Vector2{w - margin, ly}, thick, st.line);
    const float sx = w * k.splitX / 100.0f;
    if (!st.column)
    DrawLineEx(Vector2{sx, ly + h * 0.025f}, Vector2{sx, h * k.splitBottom / 100.0f}, thick, st.line);

    // The rows: the bar of the chosen one (under the words), the name on the left, the value on the right.
    for (int v = 0; v < L.visible && s.first + v < rowCount(s); ++v)
    {
        const int r = s.first + v;
        const float yc = rowCentre(L, v);
        const float g = std::clamp(s.glow[r], 0.0f, 1.0f);
        if (g > 0.004f)
        {
            const float half = L.rowGap * 0.42f, d0 = st.lean * -half, d1 = st.lean * half;
            const Vector2 q[4] = {Vector2{L.x0 + d0, yc - half}, Vector2{L.x0 + d1, yc + half}, Vector2{L.x1 + d1, yc + half},
                                  Vector2{L.x1 + d0, yc - half}};
            drawBar(st, q, g, h);
        }
        const bool on = r == s.selected;
        const bool grey = greyed(s, r) || (r == applyRow(s) && !(s.map ? mapChanged(s) : changed(s)));
        const Color c = grey ? kGrey : on ? kRowOn : kRowOff;
        const Vector2 m = measure(st, rowName(s, r), L.rowSize, L.rowSize * 0.12f);
        text(st, rowName(s, r), Vector2{w * k.listX / 100.0f, yc - m.y * 0.5f}, L.rowSize, L.rowSize * 0.12f, c);
        const std::string vt = valueText(s, r);
        if (!vt.empty())
        {
            float size = L.rowSize * 0.9f;
            Vector2 vm = measure(st, vt.c_str(), size, size * 0.12f);
            // a long value on a narrow screen (4:3): smaller, never over the row's name
            const float room = L.x1 - L.inset - (w * k.listX / 100.0f + m.x + L.rowSize);
            if (vm.x > room && room > 0.0f)
            {
                size *= std::max(0.5f, room / vm.x);
                vm = measure(st, vt.c_str(), size, size * 0.12f);
            }
            text(st, vt.c_str(), Vector2{L.x1 - L.inset - vm.x, yc - vm.y * 0.5f}, size, size * 0.12f,
                 grey ? kGrey : on ? kGold : kRowOff);
        }
    }
    // More rows above or below: a small gold arrow.
    const float ax = (L.x0 + L.x1) * 0.5f, as = std::max(3.0f, h * 0.008f);
    if (s.first > 0)
        tri(Vector2{ax, L.listTop - as * 2.2f}, Vector2{ax - as, L.listTop - as * 0.8f}, Vector2{ax + as, L.listTop - as * 0.8f}, kGold);
    if (s.first + L.visible < rowCount(s))
    {
        const float yb = L.listTop + L.rowGap * L.visible;
        tri(Vector2{ax, yb + as * 2.2f}, Vector2{ax - as, yb + as * 0.8f}, Vector2{ax + as, yb + as * 0.8f}, kGold);
    }

    // OPTIONS > SAVES: its actions on the right, in place of the picture and the words.
    const bool savesHere = s.tab == 1 && s.selected == OPT_SAVES;
    const bool modsHere = g_modsPage && s.tab == kModsTab && s.selected == MOD_FOLDER;
    if (savesHere)
        drawSaves(st, s, L, h);
    else if (modsHere)
        drawMods(st, s, L, h);
    else if (s.map)
        drawMapColumn(st, s, L, h);
    else
    {
        // On the right: the picture's place (none without a file for the row), then what the chosen row does.
        const Row &row = sec(s).rows[s.selected];
        const Rectangle P = L.picture;
        const float thin = std::max(1.0f, h * 0.0018f);
        // MODS: words only (his choice of 15/12/2026); SAVE TEXTURES shows its example picture under them
        const char *chosen = row.count ? row.values[std::clamp(s.value[s.tab][s.selected], 0, row.count - 1)].label : "";
        const Texture2D *pic = rowPicture(row.name, chosen);
        const bool words = g_modsPage || !pic;
        if (!words)
            drawRowPicture(st, *pic, P, thin);
        const float ts = h * k.textSize / 100.0f, gap = std::max(1.0f, k.textGap);
        const float tx = L.colX0, maxW = L.colX1 - L.colX0, bottom = h * k.splitBottom / 100.0f;
        float y = words ? P.y : P.y + P.height + h * 0.03f;
        if (y + ts * 1.2f <= bottom)
            text(titles(st), row.name, Vector2{tx, y}, ts * 1.2f, ts * 1.2f * (st.column ? 0.06f : 0.12f), kGold);
        y += ts * 1.2f * gap;
        y = paragraph(st, row.about, tx, y, maxW, ts, gap, bottom, kText);
        if (row.count)
        {
            const Value &val = row.values[std::clamp(s.value[s.tab][s.selected], 0, row.count - 1)];
            y += ts * 0.5f;
            if (y + ts <= bottom)
                text(st, val.label, Vector2{tx, y}, ts, ts * 0.12f, kGold);
            y += ts * gap;
            if (*val.about)
                y = paragraph(st, val.about, tx, y, maxW, ts, gap, bottom, kText);
        }
        if (greyed(s, s.selected))
        {
            y += ts * 0.5f;
            y = paragraph(st, s.selected == ROW_RENDERER ? "The video card's file (sor-gs.dll) is missing: download the package again."
                                                         : "Needs the video card: choose DIRECTX 11, DIRECTX 12 or VULKAN in RENDERER.",
                          tx, y, maxW, ts, gap, bottom, kDim);
        }
        if (*row.credit)
        {
            y += ts * 0.5f;
            y = paragraph(st, row.credit, tx, y, maxW, ts * 0.8f, gap, bottom, kDim);
        }
        if (g_modsPage && pic && s.selected == MOD_DUMP && y + ts + P.height <= bottom)
            drawRowPicture(st, *pic, Rectangle{P.x, y + ts, P.width, P.height}, thin); // the example of what is saved
    }

    // The line at the bottom: a message for a moment, otherwise the keys.
    const char *hint =
        (s.inSaves && s.armed >= 0)                ? s.armedText.c_str()
        : (s.inMods && s.modArmed)                 ? s.armedText.c_str()
        : (s.message && GetTime() < s.messageUntil) ? s.message
        : s.inSaves ? "UP / DOWN: CHOOSE      LEFT / RIGHT: ANOTHER COPY      ENTER: DO IT      ESC: BACK TO OPTIONS"
        : savesHere ? "Q / E OR L1 / R1: SECTION      UP / DOWN: CHOOSE      ENTER OR RIGHT: INTO SAVES      ESC: BACK"
        : s.inMods ? "UP / DOWN: CHOOSE      LEFT / RIGHT: KIND OR BUTTON      ENTER: DO IT      WHEEL: SCROLL      ESC: BACK"
        : modsHere ? "UP / DOWN: CHOOSE      ENTER OR RIGHT: INTO MODS      ESC: BACK"
        : s.map == 1 ? "UP / DOWN: CHOOSE      ENTER: PRESS THE NEW KEY      ESC: BACK TO CONTROLS"
        : s.map == 2 ? "UP / DOWN: CHOOSE      LEFT / RIGHT: ANOTHER BUTTON      ENTER: PRESS THE NEW ONE      ESC: BACK TO CONTROLS"
        : g_modsPage ? "UP / DOWN: CHOOSE      LEFT / RIGHT: CHANGE      ENTER: DO IT, APPLY OR BACK      ESC: BACK"
                    : "Q / E OR L1 / R1: SECTION      UP / DOWN: CHOOSE      LEFT / RIGHT: CHANGE      ENTER: APPLY OR BACK      ESC: BACK";
    const float hs = h * k.hintSize / 100.0f;
    const Vector2 hm = measure(st, hint, hs, hs * 0.15f);
    text(st, hint, Vector2{w * 0.5f - hm.x * 0.5f, h * k.hintY / 100.0f - hm.y * 0.5f}, hs, hs * 0.15f, kDim);
}

namespace
{
    // In the C library's list and in Windows' own (sor-gs.dll reads it when it loads); nullptr removes it.
    void setEnv(const char *name, const char *value)
    {
        const std::string e = std::string(name) + "=" + (value ? value : "");
        _putenv(e.c_str());
        SetEnvironmentVariableA(name, value);
    }
}

void sorSettingsUnload()
{
    if (g_rowPicture.id)
        UnloadTexture(g_rowPicture);
    if (g_preview.id)
        UnloadTexture(g_preview);
    g_rowPicture = g_preview = Texture2D{};
    g_rowPictureKey.clear();
    g_previewKind = -1;
}

void sorSettingsStart()
{
    sorSalviAllAvvio(); // a copy of this disc's saves when they changed, as the launcher at every PLAY
    State s;
    load(s);
    const bool gpu = gpuOf(s);
    char graphics[32], wide[8], sharp[8], fov[8];
    if (gpu)
        std::snprintf(graphics, sizeof graphics, "gpu %d %d", kScales[std::clamp(s.value[0][ROW_RESOLUTION], 0, 5)], s.value[0][ROW_RENDERER] + 1);
    else
        std::snprintf(graphics, sizeof graphics, "cpu");
    std::snprintf(wide, sizeof wide, "%d", s.value[0][ROW_SCREEN] >= 2 && !gpu ? 1 : s.value[0][ROW_SCREEN]);
    std::snprintf(sharp, sizeof sharp, "%d", s.value[0][ROW_SHARPNESS]);
    const int fieldOfView = 100 + 10 * s.value[0][ROW_FOV];
    std::snprintf(fov, sizeof fov, "%d", fieldOfView);
    const bool nopost = s.value[0][ROW_POST] == 0, vignette = s.value[0][ROW_POST] == 2;
    const char *noVignette = (nopost || !vignette) ? "1" : nullptr;
    setEnv("SOR_GRAPHICS", graphics);
    setEnv("SOR_WIDESCREEN", wide);
    setEnv("SOR_60HZ", s.value[0][ROW_FRAMERATE] == 0 ? "1" : "0");
    setEnv("SORGS_SHARPNESS", sharp);
    setEnv("SORGS_FXAA", s.value[0][ROW_ANTIALIASING] == 0 ? "1" : "0");
    setEnv("SORGS_VSYNC", s.value[0][ROW_VSYNC] == 0 ? "1" : "0");
    setEnv("SORGS_OSD", s.value[0][ROW_OSD] == 1 ? "1" : "0");
    setEnv("SOR_NO_POST", nopost ? "1" : nullptr);
    setEnv("SOR_NO_VIGNETTE", noVignette);
    setEnv("SOR_NO_HAZE", noVignette);
    setEnv("SOR_NO_DOF", noVignette);
    setEnv("SOR_FOV", fieldOfView != 100 ? fov : nullptr);
    const bool wantFull = s.value[1][OPT_DISPLAY] == 1;
    setEnv("SOR_FULLSCREEN", wantFull ? "1" : "0");
    setEnv("SOR_AUDIO_STRETCH", s.value[1][OPT_SMOOTH] == 0 ? "1" : "0");
    std::printf("[sor] settings at START: display %s, music %d, effects %d, smooth audio %s\n", wantFull ? "full screen" : "window",
                s.value[1][OPT_MUSIC], s.value[1][OPT_EFFECTS], s.value[1][OPT_SMOOTH] == 0 ? "on" : "off");
    char speed[4];
    std::snprintf(speed, sizeof speed, "%d", s.value[2][CTL_MOUSE_SPEED] + 1);
    const char *toggle = s.value[2][CTL_TOGGLE] == 0 ? "off" : vToggle[s.value[2][CTL_TOGGLE]].keys + 7;
    setEnv("SOR_PAD_SWAP", s.value[2][CTL_BUTTONS] == 1 ? "1" : "0");
    setEnv("SOR_CAMERA_MODE", vCamera[s.value[2][CTL_CAMERA]].keys + 7);
    setEnv("SOR_PAD_INVERT_Y", s.value[2][CTL_VERTICAL] == 1 ? "1" : "0");
    setEnv("SOR_PAD_INVERT_X", s.value[2][CTL_HORIZONTAL] == 1 ? "1" : "0");
    setEnv("SOR_MOUSE_LOOK", s.value[2][CTL_MOUSE_LOOK] == 0 ? "1" : "0");
    setEnv("SOR_MOUSE_SPEED", speed);
    setEnv("SOR_MOUSE_INVERT_Y", s.value[2][CTL_MOUSE_Y] == 1 ? "1" : "0");
    setEnv("SOR_VIBRATION", s.value[2][CTL_VIBRATION] == 0 ? "1" : "0");
    setEnv("SOR_HIT_MARKER", s.value[2][CTL_HIT_MARKER] == 0 ? "1" : "0");
    setEnv("SOR_TOGGLE", toggle);
    std::string cheats;
    for (int r = 0; r < DBG_APPLY; ++r)
        if (*kCheats[r] && s.value[3][r] == 1)
            cheats += (cheats.empty() ? "" : ",") + std::string(kCheats[r]);
    setEnv("SOR_CHEATS", cheats.c_str());
    setEnv("SOR_DEBUG_PANEL", s.value[3][DBG_PANEL] == 1 ? "1" : "0");
    setEnv("SOR_FREECAM", s.value[3][DBG_FREECAM] == 1 ? "1" : "0");
    setEnv("SOR_ACTORS", s.value[3][DBG_ACTORS] == 1 ? "1" : "0");
    setEnv("SORGS_WIREFRAME", s.value[3][DBG_WIREFRAME] == 1 ? "1" : "0");
    {   // the keyboard and controller maps, as the launcher's PLAY (Launcher.cs MapEnv): only what differs from the game's table
        std::string keys, pads;
        for (int i = 0; i < kKeyCount; ++i)
            if (s.savedKeys[i] != kKeyDefaults[i])
                keys += (keys.empty() ? "" : ";") + std::string(kMapNames[i]) + "=" + s.savedKeys[i];
        for (int i = 0; i < kPadCount; ++i)
            if (s.savedPads[i] != kPadNames[i])
                pads += (pads.empty() ? "" : ";") + std::string(kMapNames[i]) + "=" + s.savedPads[i];
        setEnv("SOR_KEYS", keys.c_str());
        setEnv("SOR_PAD_BUTTONS", pads.c_str());
        std::printf("[sor] settings at START: keys %s, controller %s\n", keys.empty() ? "standard" : keys.c_str(), pads.empty() ? "standard" : pads.c_str());
        std::fflush(stdout);
    }
    {   // MODS, as the launcher's PLAY: the packs, ReShade (sor-gs.dll reads SOR_RESHADE when it starts), the dumps
        const bool mods = s.value[kModsTab][MOD_TEXTURES] == 0, reshade = s.value[kModsTab][MOD_RESHADE] == 0;
        const bool dump = s.value[kModsTab][MOD_DUMP] == 1;
        setEnv("SORGS_MODS", mods ? "1" : "0");
        setEnv("SORGS_TEXDUMP", dump ? "1" : "0");
        setEnv("SOR_RESHADE", reshade ? "1" : "0");
        setEnv("DISABLE_VK_LAYER_reshade_1", reshade ? nullptr : "1");
        std::printf("[sor] settings at START: mods: texture mods %s, reshade %s, save textures %s\n", mods ? "on" : "off",
                    reshade ? "on" : "off", dump ? "on" : "off");
        std::fflush(stdout);
        if (mods)
            sorModsAllAvvio(); // the drawings of CUSTOM KIT saved since the last pack (Kit.BeforePlay)
    }
    const int vu1 = s.value[4][SPD_VU1], upFix = s.value[4][SPD_UPFIX]; // VU1 and TIMINGS: sorSettingsEarly
    {
        const UpFix &u = kUpFix[upFix]; // 0 (SPECIAL) passes nothing, as the launcher
        auto put = [&](const char *name, const char *v) { setEnv(name, upFix > 0 && *v ? v : nullptr); };
        put("SORGS_HALFPIXEL", u.halfPixel);
        put("SORGS_NATIVESCALING", u.nativeScaling);
        put("SORGS_ROUNDSPRITE", u.roundSprite);
        put("SORGS_MERGESPRITE", u.mergeSprite);
        put("SORGS_BILINEAR", u.bilinear);
    }
    std::printf("[sor] settings at START: speed tests: VU1 %s, timings %s, upscale fix %s\n", vVu1[vu1].label,
                s.value[4][SPD_TIMINGS] == 1 ? "on" : "off", vUpFix[upFix].label);
    std::printf("[sor] settings at START: debug cheats \"%s\", free camera %d, wireframe %d, engine panel %d, actor list %d\n",
                cheats.c_str(), s.value[3][DBG_FREECAM], s.value[3][DBG_WIREFRAME], s.value[3][DBG_PANEL], s.value[3][DBG_ACTORS]);
    std::printf("[sor] settings at START: buttons %s, camera %s %s, mouse look %s speed %s %s, toggle %s, vibration %s\n",
                vButtons[s.value[2][CTL_BUTTONS]].label, vVertical[s.value[2][CTL_VERTICAL]].label,
                vHorizontal[s.value[2][CTL_HORIZONTAL]].label, vMouseLook[s.value[2][CTL_MOUSE_LOOK]].label, speed,
                vMouseY[s.value[2][CTL_MOUSE_Y]].label, toggle, vVibration[s.value[2][CTL_VIBRATION]].label);
    std::printf("[sor] settings at START (%s): SOR_GRAPHICS=%s SOR_WIDESCREEN=%s SOR_60HZ=%s SORGS_SHARPNESS=%s "
                "SORGS_FXAA=%s SORGS_VSYNC=%s SORGS_OSD=%s, post effects %s, field of view %d\n",
                std::getenv("SOR_SETTINGS_TEST") ? "test file" : "launcher.ini", graphics, wide,
                s.value[0][ROW_FRAMERATE] == 0 ? "1" : "0", sharp, s.value[0][ROW_ANTIALIASING] == 0 ? "1" : "0",
                s.value[0][ROW_VSYNC] == 0 ? "1" : "0", s.value[0][ROW_OSD] == 1 ? "1" : "0", vPost[s.value[0][ROW_POST]].label,
                fieldOfView);

    // SCREEN: the window took its shape before the menu (ps2_runtime.cpp). Read again; a window (not full screen,
    // not maximized) takes the new shape, keeping its height.
    const int before = sorSuperwideOn() ? 3 : sorUltrawideOn() ? 2 : sorWidescreenOn() ? 1 : 0;
    sorWideReread();
    const int after = sorSuperwideOn() ? 3 : sorUltrawideOn() ? 2 : sorWidescreenOn() ? 1 : 0;
    if (after != before)
    {
        const int m = GetCurrentMonitor();
        const bool full = GetScreenWidth() >= GetMonitorWidth(m) && GetScreenHeight() >= GetMonitorHeight(m);
        const bool keep = full || IsWindowMaximized() || IsWindowState(FLAG_WINDOW_HIDDEN);
        if (!keep)
        {
            const int hh = GetScreenHeight();
            SetWindowSize(after == 0 ? hh * 4 / 3 : hh * (after == 3 ? 96 : after == 2 ? 64 : 48) / 27, hh);
        }
        std::printf("[sor] settings at START: screen shape %d -> %d (%s)\n", before, after,
                    keep ? "full screen, maximized or hidden: the window stays" : "the window takes the new shape");
    }

    // DISPLAY: the window or full screen as chosen (the same switch as F11); a hidden test window stays as it is.
    if (!IsWindowState(FLAG_WINDOW_HIDDEN))
    {
        const int m = GetCurrentMonitor();
        const bool isFull = GetScreenWidth() >= GetMonitorWidth(m) && GetScreenHeight() >= GetMonitorHeight(m);
        if (isFull != wantFull)
        {
            sorSchermoIntero(GetWindowHandle());
            std::printf("[sor] settings at START: display -> %s\n", wantFull ? "full screen" : "window");
        }
    }
    std::fflush(stdout);
}

// SPEED TESTS' VU1 ENGINE and TIMINGS are read by the engine as it is built, before the start screen opens
// (main_sor.cpp: sorVu1Installa, and SOR_TEMPI in many places): their saved values go into the environment here, so a
// change made on the start screen is used from the next start of the game.
void sorSettingsEarly()
{
    // Tests of the actions without a window: SOR_REPORT_TEST makes the report zip, SOR_UPDATES_TEST asks GitHub
    // (SOR_FAKE_RELEASE gives the answer); the results go to the log.
    if (std::getenv("SOR_REPORT_TEST"))
        sorAzioneReport();
    if (const char *t = std::getenv("SOR_SAVES_TEST"))
        sorSalviProva(t);
    if (const char *t = std::getenv("SOR_MODS_TEST")) // MODS FOLDER, CUSTOM KIT, the kit at START; then the game closes
        sorModsProva(t);
    if (const char *t = std::getenv("SOR_KEYS_TEST")) // KEYBOARD and CONTROLLER step by step; then the game closes
        mapTest(t);
    if (std::getenv("SOR_UPDATES_TEST"))
    {
        sorAzioneUpdates();
        std::string m;
        for (int i = 0; i < 250; ++i)
        {
            if (sorAzioneMessaggio(m) && m.rfind("CHECKING", 0) != 0)
                break;
            WaitTime(0.1);
        }
    }
    State s;
    load(s);
    const int vu1 = s.value[4][SPD_VU1];
    setEnv("SOR_VU1", vu1 == 1 ? "pcsx2" : vu1 == 2 ? "confronto" : "nostro");
    setEnv("SOR_TEMPI", s.value[4][SPD_TIMINGS] == 1 ? "1" : nullptr);
    std::printf("[sor] settings before the start screen: VU1 %s, timings %s\n", vVu1[vu1].label,
                s.value[4][SPD_TIMINGS] == 1 ? "on" : "off");
    std::fflush(stdout);
}
