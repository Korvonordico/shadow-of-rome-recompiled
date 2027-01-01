// Shadow of Rome PC port - looking around with the mouse (launcher: CONTROLS > MOUSE LOOK, MOUSE SPEED, MOUSE Y),
// and the picture of the video card brought back when the game window gets the focus again.
//
// Environment (the launcher's Play sets them, like SOR_PAD_SWAP):
//   SOR_MOUSE_LOOK=1       on (the launcher's default). Missing or 0: off, nothing here touches the pointer or the pad,
//                          the game is exactly as before (test runs that start sor.exe by hand stay as they were).
//   SOR_MOUSE_SPEED=1..10  how fast the mouse turns the camera (5).
//   SOR_MOUSE_INVERT_Y=1   moving the mouse forward works as pulling the stick down instead of pushing it up.
//
// Main thread: the window loop (PS2Runtime::run in ps2_runtime.cpp) calls sorTurnoFinestra() once per turn, after
// EndDrawing (raylib has just read the mouse and the keys). There:
// - The pointer is taken (hidden and kept inside the window: raylib's DisableCursor, GLFW's "disabled" cursor with raw
//   mouse motion) when the player clicks in the game window, or once at start when the game starts in full screen.
//   It is given back (EnableCursor) with Alt (either), with Esc when no action of the keyboard mapping uses Esc
//   (pc/sor_tasti.cpp; Esc is free with the standard keys), when the window loses the focus (Alt+Tab), and while the
//   engine panel (F12) is open; a click takes it again. Alt can never be an action's key (the launcher and the game
//   refuse it), so Alt only frees the pointer (and Alt+Enter still switches full screen).
// - While the pointer is taken, the mouse movement is summed up: for the right stick, or for the free camera while it
//   is detached (pc/sor_camera.cpp).
// - When the window gets the focus back (Alt+Tab, restored from the taskbar), sorGsRiprendi() (pc/sor_profilo.cpp)
//   shows the video card's window again over the whole game window: "[sor] focus back: picture restored".
// Game thread:
// - Direct mouse camera (the normal camera while playing): a hook on classCAMERA_CTRL::move (0x269450), registered only
//   with MOUSE LOOK on, turns the mouse movement straight into the game camera's own angles, like a PC game (details
//   below, "How the direct camera works").
// - sorMouseStick() (from PSPadBackend::readState, ps2_pad.cpp, port 0), only in the camera types the game drives
//   itself (see below): the movement since the last pad read becomes a right stick value, with a small smoothing, added
//   to the controller's stick and to the camera keys, clamped to the stick's range. When the mouse stops the value goes
//   back to the centre within a few reads (no drift).
//   The game ignores small stick values (a dead zone, func_12CEB0/func_12CD40: v = byte - 0x80, 0 while |v| <= dz,
//   then 0x80 * (v - dz) / (0x7F - dz)); dz is a byte of the game's pad data (0x4BC400 + 0x1FC * [0x4BC400 + 0xF24]
//   + 0x505), read here so that the camera turns in proportion to the mouse, even for small movements.
// - sorMouseFreeCamera(): the movement as angles for the free camera (pc/sor_camera.cpp), same degrees per pixel.
// Log: "[sor] mouse look: on, speed 5, invert off" at start; "[sor] mouse: captured" / "[sor] mouse: released (...)";
// "[sor] mouse camera: direct (yaw 0x4C8B62, pitch 0x4C8B60), auto-level off ..." the first time the mouse turns the
// camera; "[sor] mouse camera: camera type 0x.. is the game's own ..." once per such type.
//
// How the direct camera works (PAL ELF, DWARF names; LAVORO-SHADOW-OF-ROME.md, 09/11, "telecamera diretta col mouse"):
// - Every frame classGAME_TASK::task_move_main calls classCAMERA_CTRL::move (Camera_ctrl 0x523230) -> free_move
//   (0x2677E0), which picks a camera type (mCtrl_type, +0x180) and runs its function (jump table 0x49FEE0). The normal
//   camera while playing is type 6 (classCAMERA_CTRL::get_normal_cam_type 0x25BE90) = move_type07 (0x264BE0).
// - move_type07 keeps its angles in the camera object itself, classCAMERA Camera (0x4C8B40), 0x1000 = one turn:
//   yaw = Camera.mDir_y (+0x22, read at its start, written back at its end), pitch = Camera.mDir_x (+0x20). The right
//   stick X adds to the yaw (mCam_analog_rx / 5 or 8 per frame, so it has a top speed). The stick Y does NOT turn the
//   pitch: it moves a target pitch = a fixed base (-0x32 or -0x8C by mAdmin +0x183) + the stick's offset (up to +0x154
//   with the stick up, -0x280 down; virtual pad bits 0x1000/0x2000), and the pitch is pulled towards that target by at
//   most 0x10 per frame. Stick released = target back to the base: that is the automatic re-levelling.
// - With the mouse: in the hook, before move runs, the angles the player chose are written into Camera.mDir_y/mDir_x
//   every frame (the "hold"), and the mouse movement is added to them (MOUSE SPEED: degrees per pixel). The game then
//   runs as always (its collision, distance and smoothing), may pull the pitch by at most 0x10 (1.4 degrees) in that
//   frame, and the next frame starts again from the player's angles: nothing drifts back. The pitch stays inside the
//   stick's own range [base - 0x280, base + 0x154] (the game's limits, so the camera is never put lower than the game
//   puts it). Which way is right and up on the screen is measured once on the game's own picture (the world-to-screen
//   matrix 0x4D3930), defaults: mouse right = yaw down, mouse up = pitch up.
// - The hold ends (the game's camera as always, re-levelling included) when the controller's right stick or the camera
//   keys move (mPad_analog_rx/ry +0xEC/+0xEE not 0), when the centre button starts (mCenter_cam_timer +0xE8), when the
//   camera type is not 6, when the area or scene changes, and after a pause of the camera control longer than 250 ms
//   (films, events, loading: then classCAMERA_CTRL::move is not called at all). The next mouse movement starts it again.
// - Camera types the game drives itself (all the others: type 7 = move_type0b in areas 0x30/0x33/0x34/0x36/0x37, which
//   sets the pitch from tables; 5 with two players; 0x16/0x19 aux cameras; events, lock and scripted shots): the mouse
//   works there as before, as the right stick. Pause menus (camera control stopped, System.mStop_flg[0] bit 0x08000000):
//   also as before; the angles chosen are kept.
//
// Mouse buttons and the wheel as keys (launcher: CONTROLS > KEYBOARD, a click or a wheel notch while a row waits;
// pc/sor_tasti.cpp names them MOUSE_LEFT ... WHEEL_DOWN). Nothing here runs unless an action uses one of them.
// - Main thread, turnoTastiMouse() right after turnoMouse(): raylib has just read the mouse (EndDrawing polls the events;
//   the wheel's movement is kept only until the next poll, so it must be read here, once per turn). The buttons count
//   only while the mouse is "usable":
//     MOUSE LOOK on:  while the pointer is taken (above). The click that takes it does nothing else.
//     MOUSE LOOK off: while the game window has the focus (raylib IsWindowFocused) and the pointer is over it (raylib
//                     IsCursorOnScreen: GLFW's "cursor entered / left" messages; in full screen it is always over it).
//     Never while the engine panel (F12) is open or the test remote control holds the keys.
//   The buttons already down when the mouse becomes usable, or pressed in the next 150 ms, are ignored until they are let
//   go: the click that takes the pointer, or the click that brings the window to the front.
// - A short click counts for at least 50 ms (the game may read the pad only 30 times a second). A wheel notch holds the
//   action down for 80 ms, then up for 60 ms before the next notch (at most 2 waiting): the game sees one press per notch.
// - Game thread: sorMouseTastoGiu(i), from sor_tasti.cpp, reads what the main thread left (atomics), with the clock.
// Log: in "[sor] keys:" (sor_tasti.cpp) the mouse inputs used; "[sor] mouse: first MOUSE_LEFT press passed to the game".
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "sor_indirizzi.h" // SA(): the game's addresses, European or American build
#include "raylib.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

bool sorTelecomandoAcceso();          // pc/sor_prove.cpp: the test remote control holds the keys
bool sorTastoDiUnAzione(int codice);  // pc/sor_tasti.cpp: true if an action of the keyboard mapping uses that key
bool sorPannelloAperto();             // pc/sor_profilo.cpp: the engine panel (F12) is open
void sorGsRiprendi();                 // pc/sor_profilo.cpp: the video card's window shown again, fitted to the game window
void sorFocusPerso();                  // pc/sor_profilo.cpp: the window in front written in the log
void sorGsAdatta();                    // pc/sor_profilo.cpp: the video card's window as big as the game window
bool sorRawMouseStart();               // pc/sor_mouse_raw.cpp: every movement read as it arrives, on its own thread
bool sorRawMouseOwnsInput();
void sorRawMouseStop();
void sorRawMouseTake(float &x, float &y);
unsigned sorTastiMouseUsati();        // pc/sor_tasti.cpp: bit i = mouse input i (MOUSE_LEFT ... WHEEL_DOWN) does an action

namespace
{
    bool g_on = false;
    int g_speed = 5;
    bool g_invert = false;
    float g_gain = 1.0f;         // (stick fraction) per (pixel per second)
    float g_degPerPx = 0.15f;    // direct camera and free camera: degrees per pixel
    float g_radPerPx = 0.002f;   // free camera: radians per pixel
    float g_unitsPerPx = 1.7f;   // direct camera: game angle units (0x1000 = one turn) per pixel
    uint8_t *g_rdram = nullptr;  // the game's memory (for the dead zone and the direct camera)

    // Direct mouse camera (see the top of the file)
    const uint32_t kCtrlMove = SA(0x269450u);      // classCAMERA_CTRL::move(this)
    const uint32_t kCamCtrl = SA(0x523230u);       // classCAMERA_CTRL Camera_ctrl
    const uint32_t kCamera = SA(0x4C8B40u);        // classCAMERA Camera
    const uint32_t kPitch = kCamera + 0x20u;   // Camera.mDir_x (sshort)
    const uint32_t kYaw = kCamera + 0x22u;     // Camera.mDir_y (sshort)
    const uint32_t kStopFlg0 = SA(0x4EA170u);      // System.mStop_flg[0]
    const uint32_t kCamCtrlStop = 0x08000000u; // the bit classCAMERA_CTRL::move tests to stand still
    const uint32_t kWorldScreen = SA(0x4D3930u);   // FMATRIX world -> screen
    const uint32_t kArea = SA(0x4BE2E8u), kScene = SA(0x4BE2E0u); // Global.Area_no, Global.Scene_no (ushort)
    const uint8_t kNormalType = 6;             // mCtrl_type of the normal camera (move_type07)
    // mCtrl_type 0x0A = move_type16 (0x262020), the camera while crouching (L2): free_move's table 0x49FEE0 entry 0x0A
    // -> 0x2681A0 -> jal 0x262020. Same angles as move_type07: yaw read from Camera.mDir_y into +0xFE, turned by
    // +-0x10 a frame with the virtual pad bits 0x4000/0x8000 (a fixed speed, so the mouse as a stick felt like a pad),
    // written back to mDir_y; pitch pulled towards a target kept at +0xFC (+-0x10 a frame by bits 0x1000/0x2000,
    // clamped to -0x280..0x154, func_131DA0). Its target is not reset each frame, so the hold writes it too.
    // (10/11/2026, the author: crouched, the mouse did not turn the view as when standing.)
    const uint8_t kCrouchType = 0x0A;
    // mCtrl_type 8 and 9 = move_type15 (0x2626A0), his back flat against a wall. Its yaw is the wall's angle (+0x170) plus
    // an offset of its own (+0xFE, kept in -0x300..0x300), moved by fixed steps with the virtual pad bits; the pitch is
    // pulled a part of the way each frame towards +0xFC (-0x280..0x154). With the mouse as a stick it was jerky and late
    // (29/12/2026, the author: «quando e' appoggiato al muro il mouse ... non e' fluido, ha anche un po' di ritardo»), so
    // there the mouse writes the offset and both pitches. SOR_MOUSE_WALL=0: as before.
    bool alMuro(int tipo) { return tipo == 8 || tipo == 9; }
    // mCtrl_type 0x0B = the same move_type15, 300 units away, while the player has the flag 0x4020 (+0x20): ladders
    // (30/12/2026, the author: there too the mouse worked like a pad). Same words, same way. SOR_MOUSE_LADDER=0: as before.
    bool sullaScala(int tipo)
    {
        static const bool on = [] { const char *e = std::getenv("SOR_MOUSE_LADDER"); return !(e && *e == '0'); }();
        return on && tipo == 0x0B;
    }
    // mCtrl_type 0x15 = move_type1b (0x260750), the fight with Arcanas (area 107): nearly a copy of move_type07, same yaw and
    // pitch in Camera.mDir_y / mDir_x, same range (30/12/2026, the author: there the mouse worked like a pad). With an enemy
    // locked (player +0x6D8) it calls move_type08 and turns by itself: then it is left alone. SOR_MOUSE_BOSS=0: as before.
    const uint8_t kBossType = 0x15;
    uint32_t agganciato() // the enemy the player has locked (player +0x6D8), 0 = none
    {
        const auto word = [](uint32_t a) { uint32_t v = 0; std::memcpy(&v, g_rdram + a, 4); return v; };
        const uint32_t node = word(SA(0x4E69E0u)), p = node >= 0x100000u && node < 0x2000000u - 8u ? word(node + 4) : 0;
        return p >= 0x100000u && p < 0x1FF8000u ? word(p + 0x6D8) : 0;
    }
    // mCtrl_type 7 = move_type0b (0x263110), the chariot race (areas 0x30, 0x33, 0x34, 0x36, 0x37; 31/12/2026, the author:
    // there the mouse worked like the pad). Its yaw follows the chariot, plus the angle of the right stick (+0xF4, +0xF6, only
    // with a bit of 0xF000 in +0xE0); the pitch comes from a table by camera distance (cam_mode_dir). While he drives
    // (step +0x17E = 2) the mouse keeps an angle of its own from the chariot, given as a stick pushed that way, and moves the
    // table's pitch for that one call. The centre button puts it back behind. SOR_MOUSE_CHARIOT=0: as before.
    const uint8_t kChariotType = 7;
    const uint32_t kMoveChariot = SA(0x263110u);
    const uint32_t kChariotYaw = SA(0x4B1CC0u);   // dir_y_rev (short): the yaw of the last frame, which it eases from
    const uint32_t kChariotPitch = SA(0x4B0D90u); // cam_mode_dir (short[]), by +0x184
    PS2Runtime::RecompiledFunction g_nextChariot = nullptr;
    float g_carYaw = 0.0f, g_carPitch = 0.0f; // from the chariot's own view, 0x1000 = one turn
    float g_carTurn = 0.0f;                   // the yaw added in this frame
    bool g_car = false;
    bool g_carSteer = false;                  // Camera_ctrl +0xDA is ours
    // move_type07 while the camera follows a locked enemy (lockTurn): in the same frame the game would add a turn of its own,
    // up to 11 degrees towards where he faces, and the right stick's 3: felt as a jerk at every change of enemy.
    const uint32_t kMoveNormal = SA(0x264BE0u);
    PS2Runtime::RecompiledFunction g_nextNormal = nullptr;
    bool g_onEnemy = false;
    // The same turn with nobody locked (1/1/2027, the author: «quando la telecamera e' libera e premo R1 ... c'e' un micro
    // scatto»): while R1 is held the game pulls the view behind him, and the hold put it back at every frame, so the view
    // jumped aside by one step (up to 22 degrees) and came back on release. SOR_LOCK_JERK=1: as before.
    bool g_held = false;
    bool sulCarro(int tipo)
    {
        static const bool on = [] { const char *e = std::getenv("SOR_MOUSE_CHARIOT"); return !(e && *e == '0'); }();
        return on && g_nextChariot && tipo == kChariotType && g_rdram[kCamCtrl + 0x17E] == 2;
    }
    bool delBoss(int tipo)
    {
        static const bool on = [] { const char *e = std::getenv("SOR_MOUSE_BOSS"); return !(e && *e == '0'); }();
        // 31/12/2026, the author against the elephant (area 117, type 0x1A): the same again. free_move picks the camera of the
        // fight by Camera_ctrl +0xF (table 0x49FF50): 0x15 move_type1b, 0x16 and 0x19 move_type07 itself, 0x17 move_type1d,
        // 0x18 move_type1e, 0x1A move_type1f, all with the same yaw and pitch words. Only 0x15 leaves an enemy locked to
        // move_type08; for the others see agganciato() in cameraDiretta.
        if (on && tipo > kBossType && tipo <= 0x1A)
            return true;
        if (!on || tipo != kBossType)
            return false;
        const auto word = [](uint32_t a) { uint32_t v = 0; std::memcpy(&v, g_rdram + a, 4); return v; };
        const uint32_t node = word(SA(0x4E69E0u)), p = node >= 0x100000u && node < 0x2000000u - 8u ? word(node + 4) : 0;
        return p >= 0x100000u && p < 0x1FF8000u && word(p + 0x6D8) == 0;
    }
    // CONTROLS > CAMERA (29/12/2026, the author: «metti la visuale libera anche per il pad ... libera di default, rifatta,
    // originale con le correzioni dei tasti»), SOR_CAMERA_MODE:
    //   free (default)  the places' own cameras left out with the mouse and with the controller; the right stick (and the
    //                   camera keys) turns the same angles the mouse turns, and the view stays where he leaves it.
    //   mixed           as free with the mouse in his hands, the game's own cameras with the controller.
    //   original        the game's own cameras with both; a held direction does not turn over there (SOR_MOUSE_RAIL).
    // Films, events, aiming, lock and first person are the game's own in all three.
    enum { CAM_FREE, CAM_MIXED, CAM_ORIGINAL };
    int g_mode = CAM_FREE;
    const uint32_t kGameInvert = SA(0x55140Du); // the game's own OPTIONS: bit 0 = camera left/right turned over, bit 1 = up/down
    std::atomic<float> g_padX{0.0f}, g_padY{0.0f}; // free: the right stick, -1..1 (right, down), taken away from the game
    float g_padVx = 0.0f, g_padVy = 0.0f;       // the same, eased
    std::chrono::steady_clock::time_point g_padLast{};
    float g_wallOff = 0.0f;      // the offset with its fraction, while the game's own word still agrees with it
    bool g_wasWall = false;      // the wall camera was on at the last frame
    int g_mouseTurn = 0;         // normal camera: how much the mouse turned the yaw in this frame
    PS2Runtime::RecompiledFunction g_nextMove = nullptr; // the game's classCAMERA_CTRL::move (or the free camera's hook)
    std::atomic<long long> g_directFino{0};    // ms: until then the mouse turns the camera directly, not via the stick
    // game thread
    const bool g_testMouse = std::getenv("SOR_MOUSE_TEST") != nullptr; // the test remote holds the keys, the mouse camera runs all the same
    bool g_hold = false;                        // the player's angles are written every frame
    float g_holdYaw = 0, g_holdPitch = 0;       // game units
    long long g_lastMoveMs = 0;
    uint32_t g_lastWhere = 0xFFFFFFFFu;
    float g_yawSign = -1.0f, g_pitchSign = 1.0f; // mouse right -> yaw change sign; mouse up -> pitch change sign
    bool g_measured = false, g_toldDirect = false;
    uint32_t g_toldTypes[8] = {};               // camera types already named in the log

    // main thread
    bool g_ready = false, g_captured = false, g_focusWas = true, g_minimizedWas = false, g_startCapture = false;
    int g_skip = 0;
    bool g_rawWanted = false;

    // shared, under g_lock
    std::mutex g_lock;
    float g_stickX = 0, g_stickY = 0; // pixels for the right stick
    float g_camX = 0, g_camY = 0;     // pixels for the free camera
    std::atomic<bool> g_freeCam{false};
    std::atomic<bool> g_raw{false};      // the movement comes from pc/sor_mouse_raw.cpp
    std::atomic<bool> g_mouseLeads{true}; // the last to move was the mouse (true) or the controller (false)
    std::atomic<bool> g_taken{false};    // g_captured, for the game thread

    // game thread
    float g_sx = 0, g_sy = 0; // smoothed stick fraction, -1..1
    std::chrono::steady_clock::time_point g_lastRead{};
    int g_deadZoneTold = -1;

    // Mouse buttons and wheel as keys (see the top of the file). Inputs 0-4: the buttons, 5: wheel up, 6: wheel down.
    constexpr int kInput = 7;
    const char *const kInputNome[kInput] = {"MOUSE_LEFT", "MOUSE_RIGHT", "MOUSE_MIDDLE", "MOUSE_X1", "MOUSE_X2", "WHEEL_UP", "WHEEL_DOWN"};
    // raylib 5.5 on Windows (GLFW): SIDE = the first side button (XBUTTON1, "back"), EXTRA = the second (XBUTTON2, "forward")
    const int kBottone[5] = {MOUSE_BUTTON_LEFT, MOUSE_BUTTON_RIGHT, MOUSE_BUTTON_MIDDLE, MOUSE_BUTTON_SIDE, MOUSE_BUTTON_EXTRA};
    constexpr long long kClicMs = 50, kRotellaGiuMs = 80, kRotellaSuMs = 60, kGraziaMs = 150;
    // main thread -> game thread
    std::atomic<unsigned> g_bottoniGiu{0};      // bit i: button i is down and counts
    std::atomic<long long> g_fino[kInput];      // ms (steady clock): input i counts as down until then (static: starts at 0)
    // main thread
    bool g_usabile = false;
    unsigned g_bloccati = 0, g_valevano = 0, g_detti = 0;
    long long g_graziaFino = 0;
    int g_tacche[2] = {0, 0};          // wheel notches waiting (up, down)
    long long g_rotellaLibera[2] = {0, 0}; // the next notch may start from then

    long long adessoMs()
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    float leggiNumero(const char *var, float base, float lo, float hi)
    {
        const char *v = std::getenv(var);
        if (!v || !*v)
            return base;
        char *end = nullptr;
        const float f = std::strtof(v, &end);
        if (end == v || !std::isfinite(f))
            return base;
        return std::max(lo, std::min(hi, f));
    }

    void leggiImpostazioni()
    {
        const char *mode = std::getenv("SOR_CAMERA_MODE"), *places = std::getenv("SOR_MOUSE_PLACES");
        g_mode = mode && !std::strcmp(mode, "original") ? CAM_ORIGINAL : mode && !std::strcmp(mode, "mixed") ? CAM_MIXED : CAM_FREE;
        if (places && *places == '1')
            g_mode = CAM_ORIGINAL;
        const char *on = std::getenv("SOR_MOUSE_LOOK");
        g_on = on && on[0] == '1';
        g_speed = static_cast<int>(leggiNumero("SOR_MOUSE_SPEED", 5.0f, 1.0f, 10.0f) + 0.5f);
        const char *inv = std::getenv("SOR_MOUSE_INVERT_Y");
        g_invert = inv && inv[0] == '1';
        // stick (camera types the game drives): speed 5 = about 1000 pixels per second is the stick pushed all the way;
        // each step 35% more or less
        const float mult = std::pow(1.35f, static_cast<float>(g_speed - 5));
        g_gain = mult / 1000.0f;
        // direct and free camera: speed 5 = 0.15 degrees per pixel (a full turn in 2400 pixels, a common PC default),
        // each step 30% more or less: 1 = 0.053, 10 = 0.56 degrees per pixel
        g_degPerPx = 0.15f * std::pow(1.3f, static_cast<float>(g_speed - 5));
        g_radPerPx = g_degPerPx * 3.14159265f / 180.0f;
        g_unitsPerPx = g_degPerPx * 4096.0f / 360.0f;
    }

    // Under g_lock: what the raw mouse did since the last call, added to what waits for the camera.
    void aggiungiRaw()
    {
        // Drain even after a failed handoff: the last raw packets still count.
        float x, y;
        sorRawMouseTake(x, y);
        if (x == 0.0f && y == 0.0f)
            return;
        g_mouseLeads.store(true);
        float &ax = g_freeCam.load() ? g_camX : g_stickX;
        float &ay = g_freeCam.load() ? g_camY : g_stickY;
        ax = std::max(-4000.0f, std::min(4000.0f, ax + x));
        ay = std::max(-4000.0f, std::min(4000.0f, ay + y));
    }

    void cattura()
    {
        DisableCursor();
        static const bool rawOn = [] { const char *e = std::getenv("SOR_MOUSE_RAW"); return !(e && *e == '0'); }();
        g_raw.store(false); // from the end of the skipped turns on (turnoMouse)
        g_rawWanted = rawOn;
        g_captured = true;
        g_taken.store(true);
        g_skip = 2; // the first movement after taking the pointer is not counted
        std::printf("[sor] mouse: captured (Alt%s frees it)%s\n", sorTastoDiUnAzione(KEY_ESCAPE) ? "" : " or Esc",
                    sorTastiMouseUsati() ? "; the click that took it is not passed to the game" : "");
        std::fflush(stdout);
    }

    void rilascia(const char *perche)
    {
        EnableCursor();
        g_captured = false;
        g_taken.store(false);
        g_raw.store(false);
        sorRawMouseStop();
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_stickX = g_stickY = g_camX = g_camY = 0;
        }
        std::printf("[sor] mouse: released (%s)%s\n", perche, std::strcmp(perche, "focus lost") == 0 ? "" : ", click in the game to take it again");
        std::fflush(stdout);
    }

    void turnoMouse(bool focused)
    {
        if (!g_on || sorTelecomandoAcceso())
            return;
        const bool panel = sorPannelloAperto();
        if (g_captured)
        {
            const bool alt = IsKeyPressed(KEY_LEFT_ALT) || IsKeyPressed(KEY_RIGHT_ALT);
            const bool esc = IsKeyPressed(KEY_ESCAPE) && !sorTastoDiUnAzione(KEY_ESCAPE);
            if (!focused)
                rilascia("focus lost");
            else if (panel)
                rilascia("engine panel open");
            else if (alt)
                rilascia("Alt");
            else if (esc)
                rilascia("Esc");
        }
        else if (focused && !panel && IsWindowReady() && !IsWindowMinimized())
        {
            if (g_startCapture || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
            {
                g_startCapture = false;
                cattura();
            }
        }
        if (!g_captured)
            return;
        const Vector2 d = GetMouseDelta();
        if (g_skip > 0)
        {
            if (--g_skip == 0 && g_rawWanted)
            {
                g_raw.store(sorRawMouseStart());
                static bool told = false;
                if (g_raw.load() && !told)
                {
                    told = true;
                    std::printf("[sor] mouse: every movement read as it arrives (raw input, own thread)\n");
                    std::fflush(stdout);
                }
            }
            return;
        }
        if (!(std::isfinite(d.x) && std::isfinite(d.y)) || (d.x == 0.0f && d.y == 0.0f))
            return;
        std::lock_guard<std::mutex> l(g_lock);
        if (g_raw.load())
        {
            if (sorRawMouseOwnsInput()) return; // a second report, not a GLFW takeover
            g_raw.store(sorRawMouseStart());
        }
        g_mouseLeads.store(true);
        float &ax = g_freeCam.load() ? g_camX : g_stickX;
        float &ay = g_freeCam.load() ? g_camY : g_stickY;
        ax = std::max(-4000.0f, std::min(4000.0f, ax + d.x));
        ay = std::max(-4000.0f, std::min(4000.0f, ay + d.y));
    }

    // Mouse buttons and wheel as keys, once per turn after turnoMouse (see the top of the file).
    void turnoTastiMouse(bool focused)
    {
        const unsigned usati = sorTastiMouseUsati();
        if (!usati)
            return;
        bool usabile = false;
        if (focused && !sorTelecomandoAcceso() && !sorPannelloAperto())
            usabile = g_on ? g_captured : IsCursorOnScreen();
        if (!usabile)
        {
            if (g_usabile)
            {   // nothing stays held
                g_usabile = false;
                g_bottoniGiu.store(0);
                for (auto &f : g_fino)
                    f.store(0);
                g_tacche[0] = g_tacche[1] = 0;
                g_valevano = 0;
            }
            return;
        }
        const long long ora = adessoMs();
        unsigned giu = 0;
        for (int b = 0; b < 5; ++b)
            if (IsMouseButtonDown(kBottone[b]))
                giu |= 1u << b;
        if (!g_usabile)
        {   // just became usable: the buttons down now (the click that took the pointer) are not passed
            g_usabile = true;
            g_bloccati = giu;
            g_graziaFino = ora + kGraziaMs;
        }
        if (ora < g_graziaFino)
            g_bloccati |= giu;
        g_bloccati &= giu; // a blocked button let go counts again at its next press
        const unsigned vale = giu & ~g_bloccati & usati & 0x1Fu;
        const unsigned nuovi = vale & ~g_valevano;
        g_valevano = vale;
        for (int b = 0; b < 5; ++b)
            if (nuovi & (1u << b))
                g_fino[b].store(ora + kClicMs); // a short click is still seen
        g_bottoniGiu.store(vale);

        // the wheel: only the vertical one (a tilting wheel's sideways steps are ignored)
        const float w = GetMouseWheelMoveV().y;
        if (std::isfinite(w) && w != 0.0f)
        {
            const int k = w > 0.0f ? 0 : 1;
            if (usati & (1u << (5 + k)))
                g_tacche[k] = std::min(2, g_tacche[k] + 1);
        }
        unsigned partite = nuovi;
        for (int k = 0; k < 2; ++k)
            if (g_tacche[k] > 0 && ora >= g_rotellaLibera[k])
            {
                --g_tacche[k];
                g_fino[5 + k].store(ora + kRotellaGiuMs);
                g_rotellaLibera[k] = ora + kRotellaGiuMs + kRotellaSuMs;
                partite |= 1u << (5 + k);
            }
        // the first press of each input in the log (proof that it reached the game's keys)
        for (int i = 0; i < kInput; ++i)
            if ((partite & (1u << i)) && !(g_detti & (1u << i)))
            {
                g_detti |= 1u << i;
                std::printf("[sor] mouse: first %s press passed to the game\n", kInputNome[i]);
                std::fflush(stdout);
            }
    }

    uint8_t rd8(uint32_t a) { return g_rdram[a & PS2_RAM_MASK]; }
    uint32_t rd32(uint32_t a)
    {
        uint32_t v;
        std::memcpy(&v, g_rdram + (a & PS2_RAM_MASK), 4);
        return v;
    }

    // The game's dead zone for the sticks (see the top of the file), 0 if it cannot be read.
    int zonaMorta()
    {
        if (!g_rdram)
            return 0;
        const uint32_t base = SA(0x4BC400u);
        const uint32_t idx = rd32(base + 0xF24u);
        if (idx > 7u)
            return 0;
        int dz = rd8(base + idx * 0x1FCu + 0x505u);
        dz = std::min(dz, 0x70);
        if (dz != g_deadZoneTold)
        {
            g_deadZoneTold = dz;
            std::printf("[sor] mouse: the game's stick dead zone is %d of 127\n", dz);
            std::fflush(stdout);
        }
        return dz;
    }

    // One stick axis: the byte the controller and the keys made, plus the mouse's fraction past the dead zone.
    uint8_t somma(uint8_t byte, float s, int dz)
    {
        if (s == 0.0f)
            return byte;
        const float mag = std::fabs(s);
        const float push = (static_cast<float>(dz) + 1.0f + mag * (127.0f - static_cast<float>(dz) - 1.0f)) / 127.0f;
        const float v = (static_cast<float>(byte) - 128.0f) / 127.0f + (s > 0 ? push : -push);
        const float c = std::max(-1.0f, std::min(1.0f, v));
        const long r = std::lround(128.0f + c * 127.0f);
        return static_cast<uint8_t>(std::max(0L, std::min(255L, r)));
    }

    // ---- Direct mouse camera (see the top of the file) ----
    uint16_t rd16(uint32_t a)
    {
        uint16_t v;
        std::memcpy(&v, g_rdram + (a & PS2_RAM_MASK), 2);
        return v;
    }
    void wr32(uint32_t a, uint32_t v) { std::memcpy(g_rdram + (a & PS2_RAM_MASK), &v, 4); }
    void wr16(uint32_t a, uint16_t v) { std::memcpy(g_rdram + (a & PS2_RAM_MASK), &v, 2); }
    float rdF(uint32_t a)
    {
        float v;
        std::memcpy(&v, g_rdram + (a & PS2_RAM_MASK), 4);
        return v;
    }
    // An angle as -0x800..0x7FF (the game stores the pitch either way).
    int angolo(uint16_t v)
    {
        int a = v & 0xFFF;
        return a >= 0x800 ? a - 0x1000 : a;
    }

    struct V3
    {
        float x, y, z;
    };
    // The direction the camera looks for pitch/yaw in game units, as move_type07 places it (Camera.mPos = target -
    // mDis * (sin(yaw+0x800) cos p, sin p, cos(yaw+0x800) cos p)).
    V3 direzione(float pitch, float yaw)
    {
        const float k = 6.28318531f / 4096.0f;
        const float p = pitch * k, y = yaw * k;
        return {-std::sin(y) * std::cos(p), std::sin(p), -std::cos(y) * std::cos(p)};
    }
    // World point -> screen through the game's matrix (as in pc/sor_camera.cpp).
    bool proietta(V3 q, float &sx, float &sy)
    {
        float m[16];
        std::memcpy(m, g_rdram + (kWorldScreen & PS2_RAM_MASK), sizeof(m));
        const float x = m[0] * q.x + m[4] * q.y + m[8] * q.z + m[12];
        const float y = m[1] * q.x + m[5] * q.y + m[9] * q.z + m[13];
        const float w = m[3] * q.x + m[7] * q.y + m[11] * q.z + m[15];
        if (!std::isfinite(w) || std::fabs(w) < 1e-6f)
            return false;
        sx = x / w;
        sy = y / w;
        return std::isfinite(sx) && std::isfinite(sy);
    }

    // A world point on the picture: tx, ty = its way from the middle (tangents: right, down), nx, ny = the same as a part of
    // the half picture (1 = the edge). The matrix puts the middle at 2048, 2048 and the edges 256 and 112 away, wide
    // screens and FIELD OF VIEW already in it (measured 1/1/2027 in 21:9: 2.37). false = behind the camera.
    bool sulloSchermo(V3 q, float &tx, float &ty, float &nx, float &ny)
    {
        float m[16];
        std::memcpy(m, g_rdram + (kWorldScreen & PS2_RAM_MASK), sizeof(m));
        const float w = m[3] * q.x + m[7] * q.y + m[11] * q.z + m[15];
        if (!std::isfinite(w) || w < 1.0f || !proietta(q, nx, ny))
            return false;
        const auto len = [&](int row) {
            const float a = m[row] - 2048.0f * m[3], b = m[4 + row] - 2048.0f * m[7], c = m[8 + row] - 2048.0f * m[11];
            return std::max(1.0f, std::sqrt(a * a + b * b + c * c));
        };
        nx -= 2048.0f;
        ny -= 2048.0f;
        tx = nx / len(0);
        ty = ny / len(1);
        nx /= 256.0f;
        ny /= 112.0f;
        return true;
    }

    // Once: which way a bigger yaw / pitch moves the picture (the look point projected with the game's own matrix).
    // Returns a short text for the log.
    const char *misuraVersi(float pitch, float yaw)
    {
        if (g_measured)
            return "measured";
        const V3 pos{rdF(kCamera + 0x00), rdF(kCamera + 0x04), rdF(kCamera + 0x08)};
        const V3 des{rdF(kCamera + 0x10), rdF(kCamera + 0x14), rdF(kCamera + 0x18)};
        V3 f{des.x - pos.x, des.y - pos.y, des.z - pos.z};
        const float dist = std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z);
        if (!std::isfinite(dist) || dist < 1e-3f)
            return "not measured (no camera distance), defaults";
        f = {f.x / dist, f.y / dist, f.z / dist};
        const V3 g = direzione(pitch, yaw);
        if (f.x * g.x + f.y * g.y + f.z * g.z < 0.98f)
            return "not measured (the camera's direction does not match its angles), defaults";
        const float d = 20.0f; // game units (1.8 degrees)
        auto punto = [&](V3 v) { return V3{pos.x + v.x * dist, pos.y + v.y * dist, pos.z + v.z * dist}; };
        float ax, ay, bx, by, cx, cy;
        if (!proietta(punto(g), ax, ay) || !proietta(punto(direzione(pitch, yaw + d)), bx, by) ||
            !proietta(punto(direzione(pitch + d, yaw)), cx, cy))
            return "not measured (projection failed), defaults";
        if (std::fabs(bx - ax) < 1e-4f || std::fabs(cy - ay) < 1e-4f)
            return "not measured (no movement on the screen), defaults";
        g_yawSign = bx > ax ? 1.0f : -1.0f;   // a bigger yaw moves the look point to the right: the view turns right
        g_pitchSign = cy < ay ? 1.0f : -1.0f; // a bigger pitch moves the look point up (screen y grows downwards)
        g_measured = true;
        return "measured";
    }

    void diciTipo(uint8_t tipo)
    {
        uint32_t &w = g_toldTypes[tipo >> 5];
        const uint32_t bit = 1u << (tipo & 31u);
        if (w & bit)
            return;
        w |= bit;
        std::printf("[sor] mouse camera: camera type 0x%02X is the game's own, the mouse works there as the right stick\n",
                    tipo);
        std::fflush(stdout);
    }

    // free: the right stick since the last frame, as mouse pixels (right, down). All the way = 130 degrees a second to the
    // side, 75 up and down; a little push is slow (the mouse's speed and MOUSE Y do not count here).
    void levetta(float &dx, float &dy)
    {
        const auto now = std::chrono::steady_clock::now();
        const float dt = std::chrono::duration<float>(now - g_padLast).count();
        g_padLast = now;
        float x = g_padX.load(), y = g_padY.load();
        const uint8_t turned = rd8(kGameInvert);
        if (turned & 1) x = -x;
        if (turned & 2) y = -y;
        const float mag = std::min(1.0f, std::sqrt(x * x + y * y)), dead = 0.18f;
        float k = 0.0f;
        if (mag > dead)
        {
            const float m = (mag - dead) / (1.0f - dead);
            k = m * (0.35f + 0.65f * m) / mag;
        }
        if (dt > 0.1f)
        {
            g_padVx = g_padVy = 0.0f;
            return;
        }
        const float ease = std::min(1.0f, dt / 0.05f);
        g_padVx += (x * k - g_padVx) * ease;
        g_padVy += (y * k - g_padVy) * ease;
        if (k == 0.0f && std::fabs(g_padVx) < 0.01f && std::fabs(g_padVy) < 0.01f)
            g_padVx = g_padVy = 0.0f;
        dx += g_padVx * 130.0f * dt / g_degPerPx;
        dy += g_padVy * 75.0f * dt / g_degPerPx * (g_invert ? -1.0f : 1.0f); // MOUSE Y is put back below
    }

    void chariotMove(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        const uint32_t zoom = rd32(kCamCtrl + 0x184), table = kChariotPitch + 2u * zoom;
        if (ctx->pc != kMoveChariot || !g_car || GPR_U32(ctx, 4) != kCamCtrl || zoom > 3u || !sulCarro(kChariotType))
            return g_nextChariot(rdram, ctx, rt);
        const uint32_t bits = rd32(kCamCtrl + 0xE0);
        const uint16_t x = rd16(kCamCtrl + 0xF4), y = rd16(kCamCtrl + 0xF6), pitch = rd16(table);
        const float a = g_carYaw * 6.2831853f / 4096.0f;
        wr32(kCamCtrl + 0xE0, bits | 0x1000u);
        wr16(kCamCtrl + 0xF4, static_cast<uint16_t>(static_cast<int16_t>(std::lround(-std::sin(a) * 16000.0f))));
        wr16(kCamCtrl + 0xF6, static_cast<uint16_t>(static_cast<int16_t>(std::lround(-std::cos(a) * 16000.0f))));
        wr16(table, static_cast<uint16_t>(static_cast<int16_t>(angolo(pitch) + std::lround(g_carPitch))));
        wr16(kChariotYaw, static_cast<uint16_t>(rd16(kChariotYaw) + std::lround(g_carTurn))); // at once, not eased
        g_nextChariot(rdram, ctx, rt);
        wr32(kCamCtrl + 0xE0, bits);
        wr16(kCamCtrl + 0xF4, x);
        wr16(kCamCtrl + 0xF6, y);
        wr16(table, pitch);
        // Steering (31/12/2026, the author: «la sterzata non disattiva mai in base a dove guardo»). The way of the left stick
        // is taken from the camera's yaw minus +0xDA (Pl_analog_data_get), and control_dir_set (0x29B2E0) steers only when
        // it is within 45 degrees of the chariot's left or right. So +0xDA = how far the view is from straight behind.
        wr16(kCamCtrl + 0xDA, static_cast<uint16_t>(static_cast<int16_t>(angolo(static_cast<uint16_t>((rd16(kYaw) - rd16(kCamCtrl + 0x170) - 0x800) & 0xFFF)))));
        g_carSteer = true;
    }

    void normalMove(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        static const bool jerk = [] { const char *e = std::getenv("SOR_LOCK_JERK"); return e && *e == '1'; }();
        const uint32_t player = GPR_U32(ctx, 5); // +0x20, bits 0x44000000: R1 held, as the function itself tests
        const bool aiming = !jerk && g_held && player >= 0x100000u && player < 0x1FF8000u && (rd32(player + 0x20) & 0x44000000u) && !rd32(player + 0x6D8);
        if (ctx->pc != kMoveNormal || !(g_onEnemy || aiming) || GPR_U32(ctx, 4) != kCamCtrl)
            return g_nextNormal(rdram, ctx, rt);
        const uint32_t bits = rd32(kCamCtrl + 0xE0);
        const uint16_t facing = rd16(kCamCtrl + 0x170);
        if (g_onEnemy)
            wr32(kCamCtrl + 0xE0, bits & ~0xF000u);
        wr16(kCamCtrl + 0x170, static_cast<uint16_t>((rd16(kYaw) + 0x800) & 0xFFF));
        g_nextNormal(rdram, ctx, rt);
        wr32(kCamCtrl + 0xE0, bits);
        wr16(kCamCtrl + 0x170, facing);
    }

    // The camera's turn towards the locked enemy in this frame, off = what is left (1/1/2027, the author: «leggermente
    // rallentato e un po' piu' morbido ... ma che sia comunque abbastanza veloce»). A spring without bounce: it starts from
    // rest, speeds up and slows down at the end. Softer in the first second on an enemy, then firmer, to keep up with him.
    // camera-test.txt in the game's folder: one number, percent of this speed, read again every two seconds (only for trying).
    float lockTurn(float off, uint32_t enemy)
    {
        static std::chrono::steady_clock::time_point last{}, testAt{};
        static uint32_t who = 0;
        static float speed = 0.0f, age = 0.0f, percent = 100.0f;
        if (!enemy)
        {
            who = 0;
            speed = 0.0f;
            return 0.0f;
        }
        const auto now = std::chrono::steady_clock::now();
        const float dt = who ? std::clamp(std::chrono::duration<float>(now - last).count(), 0.004f, 0.05f) : 1.0f / 60.0f;
        last = now;
        if (enemy != who)
        {
            who = enemy;
            age = 0.0f;
        }
        age += dt;
        if (now >= testAt)
        {
            testAt = now + std::chrono::seconds(2);
            percent = 100.0f;
            if (FILE *f = std::fopen("camera-test.txt", "r"))
            {
                float v;
                if (std::fscanf(f, "%f", &v) == 1 && std::isfinite(v))
                    percent = std::clamp(v, 20.0f, 400.0f);
                std::fclose(f);
            }
        }
        const float w = (9.0f + 7.0f * std::clamp(age - 0.5f, 0.0f, 1.0f)) * percent / 100.0f;
        const float top = 3400.0f * percent / 100.0f; // about 300 degrees a second
        // critically damped, the exact step (stable at any frame rate)
        const float e = std::exp(-w * dt), c = (speed - w * off) * dt;
        const float turn = off - (off - c) * e;
        speed = (speed - w * c) * e;
        speed = std::clamp(speed, -top, top);
        return std::clamp(turn, -top * dt, top * dt);
    }

    // Before classCAMERA_CTRL::move, once per frame (game thread).
    void cameraDiretta()
    {
        const long long ora = adessoMs();
        const bool pausa = g_lastMoveMs == 0 || ora - g_lastMoveMs > 250;
        g_lastMoveMs = ora;
        const uint32_t dove = (static_cast<uint32_t>(rd16(kArea)) << 16) | rd16(kScene);
        if (pausa || dove != g_lastWhere)
        {
            g_hold = false;
            std::lock_guard<std::mutex> l(g_lock);
            if (!g_freeCam.load())
            {
                float x, y;
                sorRawMouseTake(x, y);
                g_stickX = g_stickY = g_sx = g_sy = 0;
            }
        }
        g_lastWhere = dove;
        g_mouseTurn = 0;
        g_onEnemy = g_held = false;
        if (!g_testMouse && !g_taken.load() && g_mode != CAM_FREE)
        {
            g_hold = false;
            g_directFino.store(0);
            return;
        }
        if (g_freeCam.load() || (rd32(kStopFlg0) & kCamCtrlStop))
        {   // the free camera has the mouse; or a menu: the game's camera stands still, the mouse as before
            g_directFino.store(0);
            return;
        }
        const uint8_t tipo = rd8(kCamCtrl + 0x180);
        const bool centra = static_cast<int16_t>(rd16(kCamCtrl + 0xE8)) > 0;
        const bool crouch = tipo == kCrouchType;
        static const bool wallOn = [] { const char *e = std::getenv("SOR_MOUSE_WALL"); return !(e && *e == '0'); }();
        const bool wall = (wallOn && alMuro(tipo)) || sullaScala(tipo);
        const bool boss = delBoss(tipo);
        g_car = false;
        g_carTurn = 0.0f;
        if (g_carSteer)
        {
            g_carSteer = false;
            wr16(kCamCtrl + 0xDA, 0);
        }
        if (sulCarro(tipo) && !centra)
        {
            g_hold = false;
            g_wasWall = false;
            g_directFino.store(ora + 250);
            float dx, dy;
            {
                std::lock_guard<std::mutex> l(g_lock);
                aggiungiRaw();
                dx = g_stickX;
                dy = g_stickY;
                g_stickX = g_stickY = 0;
            }
            if (g_mode == CAM_FREE)
                levetta(dx, dy);
            else if (!g_mouseLeads.load() || rd16(kCamCtrl + 0xEC) || rd16(kCamCtrl + 0xEE))
                return; // the controller: the game's own
            if (g_testMouse)
            {
                static const bool scripted = std::getenv("SOR_MOUSE_SCRIPT") != nullptr;
                static unsigned last = 0;
                FILE *f = scripted && sorTelecomandoAcceso() ? std::fopen("pulse.txt", "r") : nullptr;
                unsigned id;
                int x, y;
                if (f && std::fscanf(f, "%u %d %d", &id, &x, &y) == 3 && id != last)
                    last = id, dx = static_cast<float>(x), dy = static_cast<float>(y);
                if (f)
                    std::fclose(f);
            }
            g_carTurn = g_yawSign * dx * g_unitsPerPx;
            g_carYaw = std::fmod(g_carYaw + g_carTurn, 4096.0f);
            const int own = angolo(rd16(kChariotPitch + 2u * (rd32(kCamCtrl + 0x184) & 3u)));
            g_carPitch += g_pitchSign * (-dy) * g_unitsPerPx * (g_invert ? -1.0f : 1.0f);
            g_carPitch = std::clamp(g_carPitch, static_cast<float>(std::min(0, -0x280 - own)), static_cast<float>(std::max(0, -0x10 - own)));
            g_car = true;
            return;
        }
        g_carYaw = g_carPitch = 0.0f; // the start, the end, the centre button: behind the chariot
        const bool leftWall = g_wasWall && !wall;
        g_wasWall = wall;
        if (leftWall && g_hold) // away from the wall: on from the view he has now
            g_holdYaw = static_cast<float>(rd16(kYaw) & 0xFFF);
        if ((tipo != kNormalType && !crouch && !wall && !boss) || centra || rd32(kCamCtrl + 0x8) != kCamera)
        {
            g_hold = false;
            g_directFino.store(0);
            if (tipo != kNormalType && !crouch && !wall && !boss)
                diciTipo(tipo);
            return;
        }
        // 29/12/2026, the author's ledge in the house of Pansa (area 020): «dove si inverte nei comandi perche' c'e' la
        // telecamera fissa». In a place with its own camera (Camera_ctrl +0x100 = its number, -1 = none) the game puts its
        // yaw over ours at every frame, and move's yaw change (+0xD2, end minus start) looked like a new cut each time: the
        // direction kept across a cut (+0xDA) was set again whenever he moved and cleared whenever he stood, so with one key
        // held he went one way and back for ever. There the mouse no longer writes the angles. SOR_MOUSE_RAIL=0: as before.
        static const bool railOn = [] { const char *e = std::getenv("SOR_MOUSE_RAIL"); return !(e && *e == '0'); }();
        static bool rail = false;
        // 29/12/2026 evening: from a new game the first place (area 070) has no camera data (+0x0 = 0) and +0x100 is still 0,
        // never set to -1: it was taken for camera number 0 and the mouse went back to the stick there. No data = no camera
        // of the place; and where those are left out (FREE, MIXED with the mouse) there is nothing to give way to.
        const bool leftOut = g_mode == CAM_FREE || (g_mode == CAM_MIXED && g_mouseLeads.load());
        if (leftOut || !rd32(kCamCtrl) || static_cast<int32_t>(rd32(kCamCtrl + 0x100)) < 0)
            rail = false;
        else if (railOn && !rail && g_hold && std::abs(static_cast<int16_t>(rd16(kCamCtrl + 0xD2))) > 4)
        {
            rail = true;
            static int told = 0;
            if (told++ < 20)
            {
                std::printf("[sor] mouse camera: area %03x, the place's own camera %d, the mouse leaves it alone\n", rd16(kArea),
                            static_cast<int32_t>(rd32(kCamCtrl + 0x100)));
                std::fflush(stdout);
            }
        }
        if (rail)
        {
            g_hold = false;
            g_directFino.store(0);
            return;
        }
        g_directFino.store(ora + 250);
        // 1/1/2027, the author: with the controller, while an enemy is locked the camera stays on him, and when the right stick
        // passes to another it turns to that one; let go, it is free again. The game alone turns it only when he is more than
        // about 35 degrees off, and only by an eighth of the rest. Here it aims at the enemy himself, like a spring (lockTurn),
        // and the stick, which changes enemy, does not move it. SOR_LOCK_CAMERA=0: as before,
        // 2: with the mouse and the keys too (for the tests).
        static const int lockCam = [] { const char *e = std::getenv("SOR_LOCK_CAMERA"); return e && *e ? std::atoi(e) : 1; }();
        const uint32_t enemy = lockCam && g_mode != CAM_ORIGINAL && !crouch && !wall && (lockCam == 2 || !g_mouseLeads.load()) ? agganciato() : 0;
        const bool onEnemy = enemy >= 0x100000u && enemy < 0x1FF8000u;
        g_onEnemy = onEnemy;
        if (!onEnemy)
            lockTurn(0.0f, 0);
        // the controller's right stick or the camera keys moved in the last frame: the game's camera as always
        if (onEnemy)
            ;
        else if (rd16(kCamCtrl + 0xEC) != 0 || rd16(kCamCtrl + 0xEE) != 0)
            g_hold = false;
        float dx, dy;
        {
            std::lock_guard<std::mutex> l(g_lock);
            aggiungiRaw();
            dx = g_stickX;
            dy = g_stickY;
            g_stickX = g_stickY = 0;
        }
        if (g_mode == CAM_FREE)
            levetta(dx, dy);
        else if (!g_mouseLeads.load())
            g_hold = false;
        if (g_testMouse)
        {
            if (!g_hold) dx = 2.0f;
            // Test remote only: one X/Y pulse per numbered command, then hands off.
            static const bool scripted = std::getenv("SOR_MOUSE_SCRIPT") != nullptr;
            static unsigned last = 0;
            if (scripted && sorTelecomandoAcceso())
                if (FILE *f = std::fopen("pulse.txt", "r"))
                {
                    unsigned id;
                    int x, y;
                    if (std::fscanf(f, "%u %d %d", &id, &x, &y) == 3 && id != last)
                    {
                        last = id;
                        dx = static_cast<float>(std::clamp(x, -4000, 4000));
                        dy = static_cast<float>(std::clamp(y, -4000, 4000));
                        std::printf("[sor] mouse camera: pulse %u %d %d area %03x type %02x\n", id, x, y, rd16(kArea), tipo);
                        std::fflush(stdout);
                    }
                    std::fclose(f);
                }
        }
        // 30/12/2026, two players (issue 9, YouTube): with an enemy locked the camera did not stay on him. There move_type07
        // turns the yaw by itself to keep him in front, and the hold put the old yaw back at every frame. While he is locked
        // the hold starts from the yaw the game left; the mouse and the stick still add to it. SOR_MOUSE_LOCK=0: as before.
        static const bool lockOn = [] { const char *e = std::getenv("SOR_MOUSE_LOCK"); return !(e && *e == '0'); }();
        if (onEnemy)
        {
            if (!g_hold)
            {
                g_holdYaw = static_cast<float>(rd16(kYaw) & 0xFFF);
                g_holdPitch = static_cast<float>(angolo(rd16(kPitch)));
                g_hold = true;
            }
            dx = dy = 0.0f;
            const uint32_t node = rd32(SA(0x4E69E0u)), p = rd32(node + 4);
            const float ex = rdF(enemy + 0x90) - rdF(p + 0x90), ez = rdF(enemy + 0x98) - rdF(p + 0x98);
            if (ex * ex + ez * ez > 60.0f * 60.0f) // on top of him the way to him means nothing
            {   // ahead of the camera = its yaw + half a turn; a way (x, z) in the game's angles = atan2(x, z)
                const float to = std::atan2(ex, ez) * (2048.0f / 3.14159265f) + 2048.0f;
                float off = std::fmod(to - g_holdYaw, 4096.0f);
                off = off > 2048.0f ? off - 4096.0f : off < -2048.0f ? off + 4096.0f : off;
                g_holdYaw = std::fmod(g_holdYaw + lockTurn(off, enemy) + 4096.0f, 4096.0f);
            }
            // who is high up or far down (towers, birds): the view goes up or down softly, only as much as it takes to keep
            // him inside the middle 60% of the picture; +0x6F0 = the point of him that is locked
            float tx, ty, nx, ny;
            if (sulloSchermo({rdF(p + 0x6F0), rdF(p + 0x6F4), rdF(p + 0x6F8)}, tx, ty, nx, ny) && std::fabs(ny) > 0.6f)
            {
                const float over = (std::atan(ty) - std::atan(ty * 0.6f / std::fabs(ny))) * (2048.0f / 3.14159265f);
                const int base = rd8(kCamCtrl + 0x183) == 1 ? -0x32 : -0x8C;
                const float step = std::clamp(-g_pitchSign * over * 0.08f, -12.0f, 12.0f);
                g_holdPitch = std::clamp(g_holdPitch + step, std::min(g_holdPitch, base - 640.0f), std::max(g_holdPitch, base + 340.0f));
            }
        }
        else if (lockOn && g_hold && !crouch && !wall && agganciato() &&
            (static_cast<int>(std::lround(g_holdYaw)) & 0xFFF) != (rd16(kYaw) & 0xFFF))
            g_holdYaw = static_cast<float>(rd16(kYaw) & 0xFFF);
        g_sx = g_sy = 0.0f;
        // the stick's own range for the pitch (see the top of the file)
        const int base = rd8(kCamCtrl + 0x183) == 1 ? -0x32 : -0x8C;
        const bool level = tipo == 0x18 || tipo == 0x1A; // these two start from 0
        const float lo = static_cast<float>(crouch || wall || level ? -0x280 : base - 0x280), hi = static_cast<float>(crouch || wall || level ? 0x154 : base + 0x154);
        if (dx != 0.0f || dy != 0.0f)
        {
            if (!g_hold)
            {
                g_holdYaw = static_cast<float>(rd16(kYaw) & 0xFFF);
                g_holdPitch = static_cast<float>(angolo(rd16(kPitch)));
                const char *come = misuraVersi(g_holdPitch, g_holdYaw);
                g_hold = true;
                if (!g_toldDirect)
                {
                    g_toldDirect = true;
                    std::printf("[sor] mouse camera: direct (yaw 0x%06X, pitch 0x%06X), auto-level off; %.3f degrees per "
                                "pixel, mouse right = yaw %+d, mouse up = pitch %+d (%s), pitch kept in %d..%d\n",
                                kYaw, kPitch, g_degPerPx, static_cast<int>(g_yawSign), static_cast<int>(g_pitchSign), come,
                                base - 0x280, base + 0x154);
                    std::fflush(stdout);
                }
            }
            if (wall)
            {
                const int own = static_cast<int16_t>(rd16(kCamCtrl + 0xFE));
                if (std::lround(g_wallOff) != own)
                    g_wallOff = static_cast<float>(own);
                g_wallOff = std::clamp(g_wallOff + g_yawSign * dx * g_unitsPerPx, -768.0f, 768.0f);
                wr16(kCamCtrl + 0xFE, static_cast<uint16_t>(static_cast<int16_t>(std::lround(g_wallOff))));
            }
            else
            {
                const long was = std::lround(g_holdYaw);
                g_holdYaw += g_yawSign * dx * g_unitsPerPx;
                g_mouseTurn = static_cast<int>(std::lround(g_holdYaw) - was);
                g_holdYaw = std::fmod(g_holdYaw, 4096.0f);
                if (g_holdYaw < 0.0f)
                    g_holdYaw += 4096.0f;
            }
            const float prima = g_holdPitch;
            float p = prima + g_pitchSign * (-dy) * g_unitsPerPx * (g_invert ? -1.0f : 1.0f);
            // inside the range; a pitch the game had already put outside it may only come back
            p = std::min(p, std::max(hi, prima));
            p = std::max(p, std::min(lo, prima));
            g_holdPitch = p;
        }
        if (!g_hold)
            return;
        g_held = true;
        if (!wall)
            wr16(kYaw, static_cast<uint16_t>(std::lround(g_holdYaw) & 0xFFF));
        wr16(kPitch, static_cast<uint16_t>(static_cast<int16_t>(std::lround(g_holdPitch))));
        if (wall)
            wr16(kCamCtrl + 0xFC, static_cast<uint16_t>(static_cast<int16_t>(std::lround(g_holdPitch))));
        if (crouch) // move_type16 pulls the pitch towards its own target: the target is the player's pitch too
        {   // and its yaw lives in +0xFE (read from mDir_y only on its first frame, written back to mDir_y at its end)
            wr16(kCamCtrl + 0xFC, static_cast<uint16_t>(static_cast<int16_t>(std::lround(g_holdPitch))));
            wr16(kCamCtrl + 0xFE, static_cast<uint16_t>(std::lround(g_holdYaw) & 0xFFF));
        }
    }

    // 28/12/2026, only reads: the author's corner loop (Octavianus flat against a wall goes left, right, left with the same
    // key held) and W pointing down the screen after a camera change. One line each time the way he is sent turns by more
    // than 67 degrees while the stick or the keys have not moved. «camera» = the camera turned it, «turned back» = he
    // walks the opposite way with the camera still. stick 0..10 +0x6B0, its raw angle +0x6B8, the way in the world +0x6BC,
    // his facing +0xB2, the wall behind +0x7B0; Camera.mDir_y +0x22, the game's own hold across cuts Camera_ctrl +0xDA.
    void diciDirezione()
    {
        static uint32_t was = 0;
        static float rawWas = 0, px = 0, pz = 0, vx = 0, vz = 0;
        static uint16_t wayWas = 0, camWas = 0;
        static int lines = 0;
        const uint32_t node = rd32(SA(0x4E69E0u)), p = node >= 0x100000u && node < 0x2000000u ? rd32(node + 4) : 0;
        if (p < 0x100000u || p >= 0x1FF8000u || lines >= 300)
            return void(was = 0);
        const float mag = rdF(p + 0x6B0), raw = rdF(p + 0x6B8), x = rdF(p + 0x90), z = rdF(p + 0x98);
        const uint16_t way = rd16(p + 0x6BC) & 0xFFFu, cam = rd16(kCamera + 0x22) & 0xFFFu;
        const auto apart = [](int a, int b) { const int d = std::abs(a - b) & 0xFFF; return d > 0x800 ? 0x1000 - d : d; };
        const float dx = x - px, dz = z - pz;
        const bool held = was == p && mag > 2.0f && std::fabs(raw - rawWas) < 0.2f;
        const bool moved = dx * dx + dz * dz > 0.25f && dx * dx + dz * dz < 10000.0f;
        const char *what = nullptr;
        if (held && apart(way, wayWas) > 0x300)
            what = "camera";
        else if (held && moved && dx * vx + dz * vz < -0.5f * std::sqrt((dx * dx + dz * dz) * (vx * vx + vz * vz)))
            what = "turned back";
        if (what)
        {
            ++lines;
            std::printf("[sor] direction: %s, same stick: way %03X->%03X, camera %03X->%03X hold %d type %02X, facing %03X wall %03X, "
                        "stick %.1f raw %.2f, at %.0f %.0f, state %08X %08X, mouse %d, area %03x\n",
                        what, wayWas, way, camWas, cam, static_cast<int16_t>(rd16(kCamCtrl + 0xDA)), rd8(kCamCtrl + 0x180),
                        rd16(p + 0xB2) & 0xFFFu, rd16(p + 0x7B0) & 0xFFFu, mag, raw, x, z, rd32(p + 0x20), rd32(p + 0x7EC),
                        g_hold ? 1 : 0, rd16(kArea));
            std::fflush(stdout);
        }
        if (!held)
            vx = vz = 0;
        if (moved)
            vx = dx, vz = dz;
        was = p, rawWas = raw, wayWas = way, camWas = cam, px = x, pz = z;
    }

    void cameraMove(uint8_t *rdram, R5900Context *ctx, PS2Runtime *rt)
    {
        if (ctx->pc == kCtrlMove && GPR_U32(ctx, 4) == kCamCtrl)
            diciDirezione();
        if (ctx->pc == kCtrlMove && GPR_U32(ctx, 4) == kCamCtrl && (g_testMouse || !sorTelecomandoAcceso()))
        {
            cameraDiretta();
            // 29/12/2026, the author: the camera always behind him with the mouse, everywhere («rimuovere totalmente la
            // telecamera fissa del gioco e lasciarla sempre dietro al personaggio»). move looks for a camera of the place
            // only when Camera_ctrl +0x0 (the area's camera data) is there; without it, it goes straight to free_move, the
            // camera behind him with the game's own care for walls. So the word is hidden for this one call. Films and
            // events do not come through here. With the controller: see g_mode.
            const uint32_t data = rd32(kCamCtrl);
            struct WallHold {
                uint32_t actor = 0, where = 0;
                float raw = 0;
                int reference = 0;
                long long last = 0;
                uint16_t written = 0;
            };
            static WallHold wall;
            const bool mouse = data && !g_freeCam.load() && (g_mode == CAM_FREE || (g_mode == CAM_MIXED && g_mouseLeads.load() && (g_taken.load() || g_testMouse)));
            const auto now = adessoMs();
            const auto release = [&]() {
                if (wall.actor && wall.where == g_lastWhere && rd16(kCamCtrl + 0xDA) == wall.written)
                    wr16(kCamCtrl + 0xDA, 0);
                wall = {};
            };
            if (wall.actor && (!mouse || wall.where != g_lastWhere || now - wall.last >= 250))
                release();
            if (mouse)
            {
                if (static_cast<int32_t>(rd32(kCamCtrl + 0x100)) >= 0)
                {   // one was on: closed as move itself closes it (0x26A810)
                    wr32(kCamCtrl + 0x100, 0xFFFFFFFFu);
                    wr32(kCamCtrl + 0x108, 0xFFFFFFFFu);
                    for (uint32_t o : {0x10Cu, 0x110u, 0x114u, 0x128u})
                        wr32(kCamCtrl + o, 0);
                }
                static bool told = false;
                if (!told)
                {
                    told = true;
                    std::printf("[sor] mouse camera: always behind him, the places' own cameras left out\n");
                    std::fflush(stdout);
                }
                struct RestorePlace
                {
                    uint32_t saved;
                    ~RestorePlace() { if (!rd32(kCamCtrl)) wr32(kCamCtrl, saved); }
                } restore{data};
                wr32(kCamCtrl, 0);
                // Pl_analog_data_get uses yaw minus +DA. The game's cut correction arrives one
                // input late and decays even with a key down. Keep the pre-cut reference only
                // for the continuous command crossing the wall camera boundary.
                const uint32_t node = rd32(SA(0x4E69E0u));
                const uint32_t p = node >= 0x100000u && node < 0x1FFFFF8u ? rd32(node + 4) : 0;
                const bool valid = p >= 0x100000u && p < 0x1FF8000u;
                const bool moving = valid && rdF(p + 0x6B0) > 2.0f;
                const float raw = moving ? rdF(p + 0x6B8) : 0;
                const int before = rd8(kCamCtrl + 0x180);
                if (wall.actor && (wall.actor != p || !moving || std::fabs(raw - wall.raw) >= 0.5f)) // a stick is never as still as a key
                    release();
                // off the wall with the key still down: he follows the mouse as everywhere else
                if (wall.actor && before == kNormalType)
                    wall.reference += g_mouseTurn;
                const int reference = rd16(kYaw) - rd16(kCamCtrl + 0xDA);
                g_nextMove(rdram, ctx, rt);
                const int after = rd8(kCamCtrl + 0x180);
                const auto flat = [](int type) { return alMuro(type); };
                if (!wall.actor && moving && ((before == kNormalType && flat(after)) ||
                                              (flat(before) && after == kNormalType)))
                    wall = {p, g_lastWhere, raw, reference, now};
                if (wall.actor && (flat(after) || after == kNormalType))
                {
                    wall.last = now;
                    const int delta = ((rd16(kYaw) - wall.reference + 2048) & 4095) - 2048;
                    wall.written = static_cast<uint16_t>(delta);
                    wr16(kCamCtrl + 0xDA, wall.written);
                }
                else if (wall.actor) release();
                return;
            }
        }
        g_nextMove(rdram, ctx, rt); // tail call, the caller's return address untouched
    }
}

// pc/sor_tasti.cpp (game thread): the controller moved or a button of it is down.
void sorMousePadUsed() { g_mouseLeads.store(false); }

// pc/main_sor.cpp, after loadELF: the settings and the game's memory.
void sorMouseInstalla(PS2Runtime &rt)
{
    g_rdram = rt.memory().getRDRAM();
    leggiImpostazioni();
    std::printf("[sor] mouse look: %s, speed %d, invert %s%s\n", g_on ? "on" : "off", g_speed, g_invert ? "on" : "off",
                g_on ? " (click in the game window to turn the camera with the mouse; Alt gives the pointer back)" : "");
    std::fflush(stdout);
    std::printf("[sor] camera: %s\n", g_mode == CAM_FREE ? "free, mouse and controller" : g_mode == CAM_MIXED ? "free with the mouse, the game's with the controller" : "the game's own");
    std::fflush(stdout);
    if (!g_on && g_mode != CAM_FREE)
        return; // MOUSE LOOK off: no hook, the game's camera exactly as before
    // After sorCameraInstalla (pc/main_sor.cpp): its hook on the same function, if any, is chained here.
    g_nextMove = rt.lookupFunction(kCtrlMove);
    if (!g_nextMove)
    {
        std::printf("[sor] mouse camera: classCAMERA_CTRL::move (0x%06X) not found, the mouse works as the right stick\n",
                    kCtrlMove);
        std::fflush(stdout);
        return;
    }
    rt.registerFunction(kCtrlMove, cameraMove);
    g_nextChariot = rt.lookupFunction(kMoveChariot);
    if (g_nextChariot)
        rt.registerFunction(kMoveChariot, chariotMove);
    g_nextNormal = rt.lookupFunction(kMoveNormal);
    if (g_nextNormal)
        rt.registerFunction(kMoveNormal, normalMove);
}

// ps2_runtime.cpp, the window loop: once per turn, after EndDrawing.
void sorTurnoFinestra()
{
    if (!IsWindowReady())
        return;
    const bool focused = IsWindowFocused();
    const bool minimized = IsWindowMinimized();
    if (!g_ready)
    {
        g_ready = true;
        g_focusWas = focused;
        g_minimizedWas = minimized;
        const char *full = std::getenv("SOR_FULLSCREEN");
        g_startCapture = g_on && full && full[0] == '1'; // full screen: the pointer is taken at start
    }
    // The video card's window always as big as the game window once it is back from a minimize, focus or not
    // (pc/sor_profilo.cpp, 17/11/2026: the black picture after a minimize).
    sorGsAdatta();
    // The focus is back (Alt+Tab, or restored from the taskbar): the video card's picture shown again.
    if (focused && !minimized && (!g_focusWas || g_minimizedWas))
        sorGsRiprendi();
    if (!focused && g_focusWas)
        sorFocusPerso();
    g_focusWas = focused;
    g_minimizedWas = minimized;
    turnoMouse(focused && !minimized);
    turnoTastiMouse(focused && !minimized);
}

// pc/sor_attori.cpp, the lock-on (game thread): is this point on the picture, and how far from its middle.
bool sorFromCentre(float x, float y, float z, float &off)
{
    float tx, ty, nx, ny;
    if (!g_rdram || !sulloSchermo({x, y, z}, tx, ty, nx, ny) || std::fabs(nx) > 1.03f || std::fabs(ny) > 1.06f)
        return false;
    off = std::sqrt(tx * tx + ty * ty);
    return true;
}

// pc/sor_tasti.cpp (game thread): the player has an enemy locked now.
bool sorAgganciato() { return g_rdram && agganciato() != 0; }

// pc/sor_tasti.cpp (game thread, every pad read): mouse input i (0-4 buttons, 5 wheel up, 6 wheel down) counts as down.
bool sorMouseTastoGiu(int i)
{
    if (i < 0 || i >= kInput)
        return false;
    if (i < 5 && (g_bottoniGiu.load() & (1u << i)))
        return true;
    return adessoMs() < g_fino[i].load();
}

// ps2_pad.cpp, PSPadBackend::readState: the mouse on the right stick (data[4] x, data[5] y; 0x80 = rest).
void sorMouseStick(int port, uint8_t *data)
{
    if (port != 0 || !data)
        return;
    // With an enemy locked the stick is the game's own: pushed left or right it passes to the next enemy on that side,
    // and the camera keeps him in front by itself. The free camera hid it (1/1/2027). SOR_LOCK_SWITCH=0: as before.
    static const bool switchOn = [] { const char *e = std::getenv("SOR_LOCK_SWITCH"); return !(e && *e == '0'); }();
    if (g_mode == CAM_FREE && adessoMs() < g_directFino.load() && !(switchOn && sorAgganciato()))
    {   // free: the stick turns the camera in cameraDiretta, the game sees it at rest
        g_padX.store((static_cast<float>(data[4]) - 128.0f) / 127.0f);
        g_padY.store((static_cast<float>(data[5]) - 128.0f) / 127.0f);
        data[4] = data[5] = 0x80;
    }
    else
    {
        g_padX.store(0.0f);
        g_padY.store(0.0f);
    }
    if (!g_on)
        return;
    const auto now = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(now - g_lastRead).count();
    g_lastRead = now;
    if (adessoMs() < g_directFino.load())
    {   // the normal camera: the mouse turns it directly (cameraDiretta), the stick is left to the controller and the keys
        g_sx = g_sy = 0.0f;
        return;
    }
    float dx, dy;
    {
        std::lock_guard<std::mutex> l(g_lock);
        aggiungiRaw();
        dx = g_stickX;
        dy = g_stickY;
        g_stickX = g_stickY = 0;
    }
    float tx = 0, ty = 0;
    if (dt > 0.0f && dt <= 0.25f) // after a long pause (loading) the old movement is dropped
    {
        dt = std::max(dt, 0.008f);
        tx = std::max(-1.0f, std::min(1.0f, dx / dt * g_gain));
        ty = std::max(-1.0f, std::min(1.0f, dy / dt * g_gain)) * (g_invert ? -1.0f : 1.0f);
    }
    // small smoothing: half of the way each read (a single flick keeps its whole size, spread over a few reads)
    g_sx += (tx - g_sx) * 0.5f;
    g_sy += (ty - g_sy) * 0.5f;
    if (tx == 0.0f && std::fabs(g_sx) < 0.02f)
        g_sx = 0.0f;
    if (ty == 0.0f && std::fabs(g_sy) < 0.02f)
        g_sy = 0.0f;
    if (g_sx == 0.0f && g_sy == 0.0f)
        return;
    const int dz = zonaMorta();
    data[4] = somma(data[4], g_sx, dz);
    data[5] = somma(data[5], g_sy, dz);
}

// pc/sor_camera.cpp: the free camera is detached / attached (the mouse goes to it instead of the stick).
void sorMouseFreeCameraOn(bool on)
{
    std::lock_guard<std::mutex> l(g_lock);
    float x, y;
    sorRawMouseTake(x, y);
    g_freeCam.store(on);
    g_hold = false;
    g_stickX = g_stickY = g_camX = g_camY = 0;
    g_sx = g_sy = 0;
}

// pc/sor_camera.cpp, once per frame while detached: the mouse movement as angles (radians; x right, y down, already
// inverted when MOUSE Y is inverted). False when there is none.
bool sorMouseFreeCamera(float &yaw, float &pitch)
{
    yaw = pitch = 0;
    if (!g_on)
        return false;
    float dx, dy;
    {
        std::lock_guard<std::mutex> l(g_lock);
        aggiungiRaw();
        dx = g_camX;
        dy = g_camY;
        g_camX = g_camY = 0;
    }
    if (dx == 0.0f && dy == 0.0f)
        return false;
    yaw = dx * g_radPerPx;
    pitch = dy * g_radPerPx * (g_invert ? -1.0f : 1.0f);
    return true;
}
