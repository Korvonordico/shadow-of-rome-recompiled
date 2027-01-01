#!/usr/bin/env python3
"""Widescreen 16:9 and 21:9 in the translated code (after every translation; run by compila_pc.sh, safe to repeat).

The PCSX2 patch for SLES-52950 (pcsx2_patches, SLES-52950_B1995E29.pnach, by sergx12) changes three constants:
the camera's horizontal field 0x3EEEEEEF -> 0x3F1F49F9 at 0x146c08/0x146c10 and 0x146e24/0x146e2c
(classCAMERA::make_view_mat), and 224.0 -> 168.0 at 0x1e757c (classAREA::area_init).
Here each constant becomes a choice made while the game runs: sorWidescreenOn() (pc/main_sor.cpp,
SOR_WIDESCREEN=1, set by the launcher), so the same sor.exe plays both ways. 21:9 (SOR_WIDESCREEN=2,
sorUltrawideOn()) widens the same constants by 64/27 / (4/3): 0x3F54629C and 224 -> 126.0."""
W16 = ("sorWidescreenOn() ? 16159 : 16110", "sorWidescreenOn() ? 18937 : 61167", "sorWidescreenOn() ? 17192 : 17248")
W21 = ("sorWidescreenOn() ? (sorUltrawideOn() ? 16212 : 16159) : 16110",
       "sorWidescreenOn() ? (sorUltrawideOn() ? 25244 : 18937) : 61167",
       "sorWidescreenOn() ? (sorUltrawideOn() ? 17148 : 17192) : 17248")
# 32:9 (SOR_WIDESCREEN=3, sorSuperwideOn()): 0x3F9F49F5 and 224 -> 84.0
W32 = ("sorWidescreenOn() ? (sorUltrawideOn() ? (sorSuperwideOn() ? 16287 : 16212) : 16159) : 16110",
       "sorWidescreenOn() ? (sorUltrawideOn() ? (sorSuperwideOn() ? 18933 : 25244) : 18937) : 61167",
       "sorWidescreenOn() ? (sorUltrawideOn() ? (sorSuperwideOn() ? 17064 : 17148) : 17192) : 17248")
# The gameplay camera tells the GS it is in use (sorWideCamera(), pc/main_sor.cpp). The films, the pause menu and
# the title menus tell it they stay 4:3 (sorFourThree(), FOUR_THREE below): the GS shows them 4:3 with black bars
# and everything else wide once the camera has been used after them. Talks and tutorial pages freeze the game with
# the wide view on screen, so they stay wide. A camera view with no gameplay camera in it (the game's own scenes)
# is 4:3 as well (gs_pcsx2_mirror.cpp).
WC = tuple(x.replace("sorWidescreenOn() ?", "sorWideCamera() ?", 1) for x in W32)
import pathlib
import sys

# The game's addresses are written as the European ones (SLES_529.50) inside SA(), as in the C++ (pc/sor_indirizzi.h).
# With "--usa TABLE" (pc/compila_usa.sh) the translation is the American executable's (SLUS_209.02): SA() gives the
# same place there, from TABLE (pc/sor_indirizzi_usa.tsv, made by strumenti/rimappa_usa.py --header); an address not
# in the table stops here.
gen = pathlib.Path(sys.argv[1])
_TAB = {}
if len(sys.argv) > 3 and sys.argv[2] == "--usa":
    for _r in open(sys.argv[3]):
        _c = _r.split()
        if len(_c) >= 2 and not _r.startswith("#"):
            _TAB[int(_c[0], 16)] = int(_c[1], 16)
    if not _TAB:
        raise SystemExit("widescreen: empty address table " + sys.argv[3])


def SA(a):
    if not _TAB:
        return a
    if a not in _TAB:
        raise SystemExit(f"widescreen: 0x{a:x} is not mapped for the American executable (strumenti/rimappa_usa.py)")
    return _TAB[a]


def F(stem, a):
    """File stem of the translated function 'stem' at the game's (European) address a, as ps2_recomp names it."""
    return f"{stem}_{SA(a):x}_0x{SA(a):x}"


def PC(a):
    return f"    ctx->pc = 0x{SA(a):x}u;\n"

DECL = ("bool sorWidescreenOn(); // sor: widescreen 16:9 (pc/widescreen_gen.py)\n"
        "bool sorUltrawideOn(); // sor: widescreen 21:9 (pc/widescreen_gen.py)\n"
        "bool sorSuperwideOn(); // sor: widescreen 32:9 (pc/widescreen_gen.py)\n"
        "bool sorWideCamera(); // sor: the gameplay camera is in use (pc/widescreen_gen.py)\n"
        "void sorFourThree(); // sor: this view stays 4:3 on a wide screen (pc/widescreen_gen.py)\n"
        "void sorCameraView(); // sor: the camera makes a view (pc/widescreen_gen.py)\n"
        "int sorVideoMode(); // sor: 60 Hz (pc/widescreen_gen.py)\n"
        "bool sorInterlaceOn(); // sor: steady picture (pc/widescreen_gen.py)\n"
        "float sorFovScale(); // sor: FIELD OF VIEW, 1 = as on the PS2 (pc/widescreen_gen.py)\n")
EDITS = {
    F("classCAMERA_make_view_mat", 0x146aa0) + ".cpp": [
        ("SET_GPR_S32(ctx, 2, (int32_t)((uint32_t)16110 << 16));",
         "SET_GPR_S32(ctx, 2, (int32_t)((uint32_t)(" + WC[0] + ") << 16));", 2),
        ("SET_GPR_U64(ctx, 2, GPR_U64(ctx, 2) | (uint64_t)(uint16_t)61167);",
         "SET_GPR_U64(ctx, 2, GPR_U64(ctx, 2) | (uint64_t)(uint16_t)(" + WC[1] + "));", 2),
    ],
    # (the FIELD OF VIEW edit of make_view_mat is added below, after this table)
    # The camera's other view (make_view_matF, the same field at 0x146718 and 0x146934) stays as on the PS2, as
    # in the PCSX2 patch: the game's own scenes keep their 4:3 look. A translation widened here by an older
    # version of this script is put back.
    F("classCAMERA_make_view_matF", 0x1465b0) + ".cpp": [
        ("SET_GPR_S32(ctx, 2, (int32_t)((uint32_t)(" + WC[0] + ") << 16));",
         "SET_GPR_S32(ctx, 2, (int32_t)((uint32_t)16110 << 16));", -1),
        ("SET_GPR_U64(ctx, 2, GPR_U64(ctx, 2) | (uint64_t)(uint16_t)(" + WC[1] + "));",
         "SET_GPR_U64(ctx, 2, GPR_U64(ctx, 2) | (uint64_t)(uint16_t)61167);", -1),
    ],
    F("classAREA_area_init", 0x1e7250) + ".cpp": [
        (f"    // 0x{SA(0x1e757c):x}: 0x3c044360  lui         $a0, 0x4360\n" + PC(0x1e757c) +
         "    SET_GPR_S32(ctx, 4, (int32_t)((uint32_t)17248 << 16));",
         f"    // 0x{SA(0x1e757c):x}: 0x3c044360  lui         $a0, 0x4360\n" + PC(0x1e757c) +
         "    SET_GPR_S32(ctx, 4, (int32_t)((uint32_t)(" + WC[2] + ") << 16));", 1),
    ],
    # 60 Hz (SOR_60HZ=N, from the launcher): the game's own video mode byte (0x551402, written by the
    # "Change video mode" screen) is set before classSYSTEM::init hands it to change_display_mode, so the
    # game starts in that mode instead of asking at every start. The game reads the byte itself to adapt.
    F("classSYSTEM_init", 0x1e9430) + ".cpp": [
        (f"    SET_GPR_ZE32(ctx, 5, (uint8_t)FAST_READ8(0x{SA(0x551402):x}u));",
         f"    if (sorVideoMode()) FAST_WRITE8(0x{SA(0x551402):x}u, sorVideoMode());\n"
         f"    SET_GPR_ZE32(ctx, 5, (uint8_t)FAST_READ8(0x{SA(0x551402):x}u));", 1),
    ],
    # Steady picture (PCSX2's "No-Interlacing" patch for SLES-52950, 0x1e9384 andi v0,v0,8 -> 0): the game
    # moves every other frame half a line up and down (interlacing); on a PC screen that makes the picture
    # shake and blur. sorInterlaceOn() (SOR_INTERLACE=1) brings the original back.
    F("classSYSTEM_wbuf_swap", 0x1e92d0) + ".cpp": [
        ("    SET_GPR_U64(ctx, 2, GPR_U64(ctx, 2) & (uint64_t)(uint16_t)8);",
         "    SET_GPR_U64(ctx, 2, GPR_U64(ctx, 2) & (uint64_t)(uint16_t)(sorInterlaceOn() ? 8 : 0));", 1),
        ("void " + F("classSYSTEM_wbuf_swap", 0x1e92d0) + "(uint8_t* rdram, R5900Context* ctx, PS2Runtime *runtime) {\n",
         "void " + F("classSYSTEM_wbuf_swap", 0x1e92d0) + "(uint8_t* rdram, R5900Context* ctx, PS2Runtime *runtime) {\n    sorHudFrame(); // sor: a new frame for the HUD (pc/main_sor.cpp)\n", 1),
    ],
}
# FIELD OF VIEW (SOR_FOV, pc/main_sor.cpp sorFovScale()): the gameplay camera's screen distance (camera+0x3C, read
# into $f25 at 0x146c04 and used for the view and the clip matrices) and the area's screen distance (224 / tan at
# 0x1e7584 in classAREA::area_init, the constant the widescreen also changes) are multiplied by 100 / percent.
EDITS[F("classCAMERA_make_view_mat", 0x146aa0) + ".cpp"].append(
    (PC(0x146c04) + "    { uint32_t bits = READ32(ADD32(GPR_U32(ctx, 17), 60)); float f; std::memcpy(&f, &bits, sizeof(f)); ctx->f[25] = f; }",
     PC(0x146c04) + "    { uint32_t bits = READ32(ADD32(GPR_U32(ctx, 17), 60)); float f; std::memcpy(&f, &bits, sizeof(f)); ctx->f[25] = f * sorFovScale(); }", 1))
EDITS[F("classAREA_area_init", 0x1e7250) + ".cpp"].append(
    (PC(0x1e7584) + "    { uint32_t bits = GPR_U32(ctx, 4); std::memcpy(&ctx->f[2], &bits, sizeof(bits)); }",
     PC(0x1e7584) + "    { uint32_t bits = GPR_U32(ctx, 4); std::memcpy(&ctx->f[2], &bits, sizeof(bits)); ctx->f[2] *= sorFovScale(); }", 1))
# Views that stay 4:3 on a wide screen: each frame they call sorFourThree() (pc/main_sor.cpp).
FOUR_THREE = (F("classMOVIE_TASK_task_move", 0x308ca0), F("classPAUSE_MENU_main", 0x349390),
              F("classPAUSE_MENU_trans", 0x349270), F("classTITLE_TASK_task_move", 0x13fb60),
              F("classPALSELECT_TASK_move_start_menu", 0x32afa0))
for stem in FOUR_THREE:
    head = "void " + stem + "(uint8_t* rdram, R5900Context* ctx, PS2Runtime *runtime) {\n"
    EDITS[stem + ".cpp"] = [(head, head + "    sorFourThree(); // sor: this view stays 4:3 on a wide screen\n", 1)]
# Every view the camera makes calls sorCameraView() (pc/main_sor.cpp): with no gameplay camera in it, the GS
# knows that one of the game's own scenes is playing.
for stem in (F("classCAMERA_make_view_mat", 0x146aa0), F("classCAMERA_make_view_matF", 0x1465b0)):
    head = "void " + stem + "(uint8_t* rdram, R5900Context* ctx, PS2Runtime *runtime) {\n"
    EDITS[stem + ".cpp"].append((head, head + "    sorCameraView(); // sor: the camera makes a view\n", 1))
# HUD not stretched on a wide screen (pc/main_sor.cpp, sorHudSqueeze): Spr_trans_sub, which draws every 2D picture,
# gives the four corners' x ($a3, $t2, stack words 8 and 0x20) to sorHudSqueeze first; every call of
# classANM_SPR::spr_gp_disp says from where it comes (sorHudCall, the "site"; the outermost call wins). The pictures
# drawn on things in the game (HUD_KEEP) are marked as not to be touched.
HUD_KEEP = ("Lock_on_cursor_disp__", "Rudis_search_all_disp__", "key_search_all_disp__", "Disp_moji_info_to_chariot__",
            "a0f4_duck_num_disp__", "classITEM_DISP_entry_arrow_icon_", "draw_life_gauge__", "throw_cursor_disp__")
DECL += ("uint32_t sorIconLine(uint8_t *rdram, uint32_t x); uint32_t sorItemBar(uint8_t *rdram, uint32_t v, uint32_t wear, int what); bool sorMenu43(); void sorHudFrame(); bool sorHudSqueeze(int32_t *x); bool sorHudSqueezeAt(uint32_t site, int32_t *x); void sorHudLog(uint32_t ra, uint32_t w1, uint32_t w8, uint32_t w10); bool sorHudCall(bool keep, uint32_t group, PS2Runtime *r, uint8_t *m, R5900Context *c, uint32_t t, uint32_t s, uint32_t f, PS2Runtime::GuestBranchKind k, const char *n); // sor: HUD not stretched (pc/widescreen_gen.py)\n")
_SP = "ADD32(GPR_U32(ctx, 29), "
EDITS[F("Spr_trans_sub__FP15classTEX_HANDLEUcUciiiiiiiiiiiiUsUsUsUsiiUcUii", 0x335b90) + ".cpp"] = [
    ("    }\n\n" + PC(0x335b90) + "\n",
     "    }\n\n" + PC(0x335b90) +
     "    { int32_t hx[4] = {(int32_t)GPR_U32(ctx, 7), (int32_t)GPR_U32(ctx, 10), (int32_t)READ32(" + _SP + "8)), (int32_t)READ32(" + _SP + "32))};\n"
     "      if (sorHudSqueeze(hx)) { SET_GPR_S32(ctx, 7, hx[0]); SET_GPR_S32(ctx, 10, hx[1]); WRITE32(" + _SP + "8), (uint32_t)hx[2]); "
     "WRITE32(" + _SP + "32), (uint32_t)hx[3]); } } // sor: HUD not stretched\n", 1)]
# The life gauges draw their bars themselves (records of type 0x356: x at +0x20, width at +0x28, 1/16 pixel, x from
# 0x7000), through classPRIM_OT_entry: those coming from a gauge function are squeezed with that gauge's pictures.
HUD_GROUPS = ((0x20f400, 0x211918), (0x20e3f0, 0x20eec8), (0x20eed0, 0x20f3fc),   # life gauges: player, boss, companion
              (0x209880, 0x209c24), (0x207490, 0x208ac0),   # classCOCKPIT: entry_number, level_disp_trans
              (0x215120, 0x215878),   # classMESSAGE::disp_char_sub, the letters of the messages
              (0x215be0, 0x215fb0))   # classMESSAGE::selbgcursor_disp, the Yes/No highlight (records 0x4C; 20/11:
                                      # it stayed wide while its window was made 4:3, and went out of it)
# Records (found with sor_hud.log, 20/11): kind in the low byte of word 1. 0x56: a rectangle, x at +0x20 and width
# at +0x28; 0x54: a picture, corners' xy at +0x20, +0x28, +0x38, +0x40; 0x44: a flat quad, corners' xy at +0x10, +0x18, +0x20, +0x28 (the salvo chain timer under the crowd gauge,
# classCOCKPIT::level_disp_trans 0x208A3C; 25/11/2026: only the last two were squeezed, the strip came out as a long wedge);
# 0x4C: a shaded quad, corners' xy at +0x18, +0x20, +0x30, +0x38 (classMESSAGE::selbgcursor_disp 0x215C70..0x215D18).
# 0x46: a flat rectangle, two corners' xy at +0x10, +0x18 (classCONFIG::select_trans 0x2F9EBC, the options highlight);
# 0x06: the same, plain (classOMAKE_TASK::trans_art 0x3FA174, the art gallery's yellow box).
# 0x42: a line strip of 5 points, xy at +0x10, +0x18, +0x20, +0x28, +0x30 (the 5th = the 1st): the three empty frames
# on the left of the objectives page (classBRIEFING_MEMO::arena_memo_trans 0x350430; 21/11, the author: three squares).
# x: 1/16 pixel from 0x7000.
# The groups' American twins are the same functions by name; these starts go into the address table
# (strumenti/rimappa_usa.py reads them here): SA(0x20f400) SA(0x20e3f0) SA(0x20eed0) SA(0x209880) SA(0x207490)
# SA(0x215120) SA(0x215be0). Each ends after its own size, the same there but for level_disp_trans (5536 against 5680).
_USA_SIZE = {0x207490: 5536}


def GEND(g0, g1):
    return SA(g0) + (_USA_SIZE.get(g0, g1 - g0) if _TAB else g1 - g0)


_site = " : ".join(f"(ra >= 0x{SA(g0):x}u && ra < 0x{GEND(g0, g1):x}u) ? 0x{SA(g0):x}u" for g0, g1 in HUD_GROUPS) + " : 0u"
EDITS[F("classPRIM_OT_entry", 0x1378e0) + ".cpp"] = [
    (PC(0x1378e0) + "\n",
     PC(0x1378e0) + "    { const uint32_t ra = GPR_U32(ctx, 31), rec = GPR_U32(ctx, 5); const uint32_t site = " + _site + "; sorHudLog(ra, READ32(ADD32(rec, 4)), READ32(ADD32(rec, 32)), READ32(ADD32(rec, 40)));\n"
     "      const uint32_t kind = READ32(ADD32(rec, 4)) & 0xFFu; const int n = kind == 0x54u || kind == 0x4Cu || kind == 0x42u || kind == 0x44u ? 4 : kind == 0x46u || kind == 0x06u ? 2 : kind == 0x56u ? 1 : 0;\n"
     f"      if (n && (site || (sorMenu43() && !(ra >= 0x{SA(0x335b90):x}u && ra < 0x{SA(0x335b90) + 0x3c8:x}u)))) {{ static const uint32_t off54[4] = {{32, 40, 56, 64}}, off4c[4] = {{24, 32, 48, 56}}, off46[4] = {{16, 24, 16, 24}}, off42[4] = {{16, 24, 32, 40}}; const uint32_t *off = kind == 0x42u || kind == 0x44u ? off42 : kind == 0x4Cu ? off4c : kind == 0x46u || kind == 0x06u ? off46 : off54; uint32_t wd[4]; int32_t hx[4];\n"
     "        for (int i = 0; i < 4; i++) { wd[i] = READ32(ADD32(rec, off[i < n ? i : 0])); hx[i] = (int32_t)(wd[i] & 0xFFFFu) - 0x7000; }\n"
     "        if (n == 1) { wd[1] = READ32(ADD32(rec, 40)); hx[1] = hx[0] + (int32_t)(wd[1] & 0xFFFFu); hx[2] = hx[0]; hx[3] = hx[1]; }\n"
     "        if (sorHudSqueezeAt(site ? site : (0x80000000u | ra), hx)) {\n"
     "          if (n == 1) { WRITE32(ADD32(rec, 32), (wd[0] & 0xFFFF0000u) | ((uint32_t)(hx[0] + 0x7000) & 0xFFFFu));\n"
     "            WRITE32(ADD32(rec, 40), (wd[1] & 0xFFFF0000u) | ((uint32_t)(hx[1] - hx[0]) & 0xFFFFu)); }\n"
     "          else for (int i = 0; i < n; i++) WRITE32(ADD32(rec, off[i]), (wd[i] & 0xFFFF0000u) | ((uint32_t)(hx[i] + 0x7000) & 0xFFFFu));\n"
     "          if (kind == 0x42u) { const uint32_t w5 = READ32(ADD32(rec, 48)); WRITE32(ADD32(rec, 48), (w5 & 0xFFFF0000u) | ((uint32_t)(hx[0] + 0x7000) & 0xFFFFu)); } } } } // sor: HUD not stretched\n", 1)]
# A translation patched before 25/11/2026 has the hook that squeezed only two corners of 0x44: put back here,
# so the edit above finds the new one in (and never adds a second hook).
_k = F("classPRIM_OT_entry", 0x1378e0) + ".cpp"
_new = EDITS[_k][0][1]
_old = _new.replace("kind == 0x42u || kind == 0x44u ? 4 : kind == 0x46u", "kind == 0x42u ? 4 : kind == 0x44u || kind == 0x46u").replace("kind == 0x42u || kind == 0x44u ? off42", "kind == 0x42u ? off42")
assert _old != _new
EDITS[_k].insert(0, (_old, _new, -1))
# 26/11/2026: the story parchment before a chapter (classSTORY_TASK) draws its picture, the bar and NEXT as records
# of kind 0x14 (corners as 0x54): squeezed too, but only while that page is on (sorStory43), so no other screen moves.
# Pre-arena briefing (Briefing task/text) also draws its full-width parchment/floorplan as kind 0x14: squeezed via
# sorHudSqueezeBriefing14 only while sorBriefing43() is active, keeping fade quads (0x44/0x46/0x56) unsqueezed.
_prev = _new
_new2 = _new.replace("kind == 0x56u ? 1 : 0", "kind == 0x56u ? 1 : kind == 0x14u && sorStory43() ? 4 : 0")
assert _new2 != _new
_new3 = _new2.replace(
    "kind == 0x14u && sorStory43() ? 4 : 0",
    "kind == 0x14u && (sorStory43() || sorBriefing43()) ? 4 : 0",
).replace(
    "if (sorHudSqueezeAt(site ? site : (0x80000000u | ra), hx)) {",
    "if (((kind == 0x14u && sorBriefing43()) ? sorHudSqueezeBriefing14 : sorHudSqueezeAt)(site ? site : (0x80000000u | ra), hx)) {",
)
assert _new3 != _new2
EDITS[_k] = [(o, _new3 if n == _new else n, c) for o, n, c in EDITS[_k]] + [(_prev, _new3, -1), (_new2, _new3, -1)]
EDITS[_k].insert(1, EDITS[_k].pop())
EDITS[_k].insert(1, EDITS[_k].pop())
DECL += ("bool sorStory43(); // sor: story page 4:3 (pc/widescreen_gen.py)\n"
         "bool sorBriefing43(); // sor: pre-arena briefing 4:3 (pc/widescreen_gen.py)\n"
         "bool sorHudSqueezeBriefing14(uint32_t site, int32_t *x); // sor: briefing kind=0x14 4:3 (pc/widescreen_gen.py)\n")
# Letters with their own widths (16/12/2026): classMESSAGE::print_move_sub moves the pen after each letter by the
# width written in the message (byte 4 of the letter's record); sorLetterWidth (pc/sor_mods.cpp) may give another
# one, from the font's letters folder. Both reads: the box measured for centring (0x216fe0) and the pen (0x217084).
DECL += ("uint32_t sorLetterWidth(uint8_t *rdram, uint32_t font, uint32_t rec, uint32_t w, uint32_t site, uint32_t v0,"
         " uint32_t v1); // sor: letter widths (pc/widescreen_gen.py)\n")
_LW = "(uint8_t)READ8(ADD32(GPR_U32(ctx, 19), 4))"
_LF = "READ32(ADD32(GPR_U32(ctx, 29), 208))"
EDITS[F("classMESSAGE_print_move_sub", 0x216a80) + ".cpp"] = [
    (PC(0x216fe0) + f"    SET_GPR_ZE32(ctx, 9, {_LW});",
     PC(0x216fe0) + f"    SET_GPR_ZE32(ctx, 9, sorLetterWidth(rdram, {_LF}, GPR_U32(ctx, 19), {_LW}, 0, GPR_U32(ctx, 2), GPR_U32(ctx, 3)));", 1),
    (PC(0x217084) + f"    SET_GPR_ZE32(ctx, 6, {_LW});",
     PC(0x217084) + f"    SET_GPR_ZE32(ctx, 6, sorLetterWidth(rdram, {_LF}, GPR_U32(ctx, 19), {_LW}, 1, GPR_U32(ctx, 2), GPR_U32(ctx, 3)));", 1)]
# The queued messages (classMESSAGE::font_prim_move_sub: the memory card checks, among others) have a printer of their
# own, with the same two pen moves; the font is $a3 there, the letter's record $s0 (16/12/2026, chat 88).
_LW2 = "(uint8_t)READ8(ADD32(GPR_U32(ctx, 16), 4))"
EDITS[F("classMESSAGE_font_prim_move_sub", 0x216290) + ".cpp"] = [
    (PC(0x2164c8) + f"    SET_GPR_ZE32(ctx, 10, {_LW2});",
     PC(0x2164c8) + f"    SET_GPR_ZE32(ctx, 10, sorLetterWidth(rdram, GPR_U32(ctx, 7), GPR_U32(ctx, 16), {_LW2}, 2, GPR_U32(ctx, 2), GPR_U32(ctx, 3)));", 1),
    (PC(0x216600) + f"    SET_GPR_ZE32(ctx, 5, {_LW2});",
     PC(0x216600) + f"    SET_GPR_ZE32(ctx, 5, sorLetterWidth(rdram, GPR_U32(ctx, 7), GPR_U32(ctx, 16), {_LW2}, 3, GPR_U32(ctx, 2), GPR_U32(ctx, 3)));", 1)]
_GP = f"if (!runtime->dispatchGuestBranch(rdram, ctx, 0x{SA(0x334c00):X}u, "
for _p in sorted(gen.glob("*.cpp")):
    _t = _p.read_text(encoding="utf-8", errors="replace")
    if _GP not in _t and "if (!sorHudCall(" not in _t:
        continue
    _keep = "true" if _p.name.startswith(HUD_KEEP) else "false"
    _grp = next((f"0x{SA(g0):x}u" for g0, g1 in HUD_GROUPS if _p.name.endswith(f"_0x{SA(g0):x}.cpp")), "0")
    EDITS[_p.name] = [(f"if (!sorHudCall({_keep}, runtime, ", f"if (!sorHudCall({_keep}, {_grp}, runtime, ", -1),
                      (f"if (!sorHudCall({_keep}, 0, runtime, ", f"if (!sorHudCall({_keep}, {_grp}, runtime, ", -1),
                      (_GP, f"if (!sorHudCall({_keep}, {_grp}, runtime, rdram, ctx, 0x{SA(0x334c00):X}u, ", _t.count(_GP) or -1)]
    if _p.name.startswith("classITEM_DISP_entry_arrow_icon_"):   # the thin line from the thing to its name (sorIconLine, pc/main_sor.cpp)
        EDITS[_p.name].append(("SET_GPR_U64(ctx, 3, GPR_U64(ctx, 17) & (uint64_t)(uint16_t)65535);",
                               "SET_GPR_U64(ctx, 3, (uint64_t)sorIconLine(rdram, GPR_U32(ctx, 17)) & (uint64_t)(uint16_t)65535);", 1))
        # the bar under a weapon's name (sorItemBar, pc/main_sor.cpp): its colour inside the frame, all of it a little lower
        EDITS[_p.name] += [
            (PC(0x205018) + "    SET_GPR_S32(ctx, 2, (int32_t)ADD32(GPR_U32(ctx, 18), 4294936400));",
             PC(0x205018) + "    SET_GPR_S32(ctx, 2, (int32_t)ADD32(GPR_U32(ctx, 18), 4294936400) + 8);", 1),
            (PC(0x205024) + "    SET_GPR_S32(ctx, 7, (int32_t)ADD32(GPR_U32(ctx, 19), 4294938624));",
             PC(0x205024) + "    SET_GPR_S32(ctx, 7, (int32_t)sorItemBar(rdram, ADD32(GPR_U32(ctx, 19), 4294938624), GPR_U32(ctx, 20), 0));", 1),
            (PC(0x205038) + "    WRITE64(ADD32(GPR_U32(ctx, 29), 0), GPR_U64(ctx, 9));",
             PC(0x205038) + "    WRITE64(ADD32(GPR_U32(ctx, 29), 0), (uint64_t)sorItemBar(rdram, GPR_U32(ctx, 9), GPR_U32(ctx, 20), 1));", 1)]
# Exact pen for his 10x20 letters (16/12/2026; both discs since 23/12/2026). classMESSAGE::print_move_sub moves the pen by tbl + ((w*hs*boxW*scale) >> 10)
# whole pixels: sorPenAdvance (pc/sor_mods.cpp) carries the cut-off fraction (1/1024 pixel) to the next letter,
# sorPenDraw hands the fraction (1/16) to disp_char_sub, which adds it to both x edges of the sprite (sll $a2,$t0,4 at
# 0x214e14 and sll $v1,$a3,4 at 0x214e34 in the American executable), and sorPenRight puts it in the right edge that the
# printer measures for centring (this+0x4F94). Everything is off unless sorPenOn() (SOR_LETTERS_EXACT, his letters).
# The European address of each place is the American one + 0x430 (same code, checked by strumenti/rimappa_usa.py).
DECL += ("void sorPenDraw(uint8_t *rdram, uint32_t sp, uint32_t penX, uint32_t penY); // sor: exact pen (pc/widescreen_gen.py)\n"
         "int32_t sorPenRight(uint8_t *rdram, uint32_t sp, uint32_t penX, uint32_t penY, int32_t prod); // sor: exact pen (pc/widescreen_gen.py)\n"
         "int32_t sorPenAdvance(uint8_t *rdram, uint32_t sp, uint32_t penX, uint32_t penY, uint32_t tbl, int32_t prod); // sor: exact pen (pc/widescreen_gen.py)\n"
         "uint32_t sorPenLeft16(uint8_t *rdram, uint32_t sp, uint32_t ra); // sor: exact pen (pc/widescreen_gen.py)\n"
         "uint32_t sorPenRight16(); // sor: exact pen (pc/widescreen_gen.py)\n")
_SPG = "GPR_U32(ctx, 29)"
EDITS.setdefault(F("classMESSAGE_print_move_sub", 0x216a80) + ".cpp", []).extend([
    (PC(0x216fb4) + "    SET_GPR_U64(ctx, 5, (uint64_t)GPR_U64(ctx, 0) + (uint64_t)GPR_U64(ctx, 0));",
     PC(0x216fb4) + f"    sorPenDraw(rdram, {_SPG}, GPR_U32(ctx, 17), GPR_U32(ctx, 21));\n"
     "    SET_GPR_U64(ctx, 5, (uint64_t)GPR_U64(ctx, 0) + (uint64_t)GPR_U64(ctx, 0));", 1),
    (PC(0x217024) + "    SET_GPR_S32(ctx, 7, SRA32(GPR_S32(ctx, 7), 10));",
     PC(0x217024) + f"    SET_GPR_S32(ctx, 7, sorPenRight(rdram, {_SPG}, GPR_U32(ctx, 17), GPR_U32(ctx, 21), GPR_S32(ctx, 7)));", 1),
    (PC(0x2170bc) + "    SET_GPR_S32(ctx, 2, SRA32(GPR_S32(ctx, 2), 10));",
     PC(0x2170bc) + f"    SET_GPR_S32(ctx, 2, sorPenAdvance(rdram, {_SPG}, GPR_U32(ctx, 17), GPR_U32(ctx, 21), GPR_U32(ctx, 4), GPR_S32(ctx, 2)));", 1)])
EDITS.setdefault(F("classMESSAGE_disp_char_sub", 0x215120) + ".cpp", []).extend([
    (PC(0x215244) + "    SET_GPR_S32(ctx, 6, (int32_t)SLL32(GPR_U32(ctx, 8), 4));",
     PC(0x215244) + f"    SET_GPR_S32(ctx, 6, (int32_t)SLL32(GPR_U32(ctx, 8), 4) + (int32_t)sorPenLeft16(rdram, {_SPG}, 0x{SA(0x216fc4):x}u));", 1),
    (PC(0x215264) + "    SET_GPR_S32(ctx, 3, (int32_t)SLL32(GPR_U32(ctx, 7), 4));",
     PC(0x215264) + "    SET_GPR_S32(ctx, 3, (int32_t)SLL32(GPR_U32(ctx, 7), 4) + (int32_t)sorPenRight16());", 1)])
# Gamma may yield. Register its continuation in BOTH dispatch layers, after the
# injected call and before end_effect. Never replay the prologue or the LUT.
_move = SA(0x2e5460)
_gamma = _move - (0x2e5460 - 0x2bdb70)
_end = _move + 0x388
_anchor = f"label_{_end:x}:"
_owner = F("classSCREFC_move", 0x2e5460)
_reg = gen / 'register_functions.cpp'
_table = _reg.read_text(encoding='utf-8')
_base = int(_table.split('g_ps2RecompiledFunctionTableBase = ', 1)[1].split('u;', 1)[0], 16)
def _entry(pc):
    return f'        g_ps2RecompiledFunctionTable[{(pc-_base)//4}] = {_owner}; // 0x{pc:x}'
_after = _entry(_end+8)
assert _table.count(_after) == 1 and _table.count(_entry(_move)) == 1
if _entry(_end) not in _table:
    if f'g_ps2RecompiledFunctionTable[{(_end-_base)//4}] =' in _table:
        raise RuntimeError('forest resume slot already occupied')
    _reg.write_text(_table.replace(_after, _entry(_end)+'\n'+_after), encoding='utf-8')
def _resume(pc):
    return f'        case 0x{pc:x}u: goto label_{pc:x};'
EDITS[_owner + ".cpp"] = [
    (_resume(_end+8), _resume(_end)+'\n'+_resume(_end+8), 1),
    (_anchor, f"""    {{
        extern bool sorForestPass(uint8_t *, uint32_t, uint32_t, uint32_t);
        if (sorForestPass(rdram, GPR_U32(ctx, 17), GPR_U32(ctx, 29), GPR_U32(ctx, 21))) {{
            SET_GPR_U32(ctx, 4, GPR_U32(ctx, 17));
            SET_GPR_U32(ctx, 5, 0u);
            SET_GPR_U32(ctx, 31, 0x{_end:x}u);
            ctx->pc = 0x{_gamma:x}u;
            if (!runtime->dispatchGuestBranch(rdram, ctx, 0x{_gamma:x}u, 0x{_end-4:x}u, 0x{_end:x}u,
                                               PS2Runtime::GuestBranchKind::DirectCall, "JAL")) return;
        }}
    }}
{_anchor}""", 1)]
_start = f"label_{_gamma+0x40:x}:"
_tail = f"    ctx->pc = 0x{_gamma+0x248:X}u;"
EDITS[f"classSCREFC_screfc_gamma_correct_{_gamma:x}_0x{_gamma:x}.cpp"] = [
    (_start, """    if (!GPR_U32(ctx, 21)) {
        extern void sorForestPalette(uint8_t *, uint32_t);
        sorForestPalette(rdram, GPR_U32(ctx, 16));
        goto sor_forest_gamma_draw;
    }
""" + _start, 1),
    (_tail, "sor_forest_gamma_draw:\n" + _tail, 1)]
for name, edits in EDITS.items():
    p = gen / name
    s = p.read_text(encoding="utf-8")
    before = s
    for a, b, c, w in zip(W16, W21, W32, WC):  # a translation patched by an older version of this script
        if w not in s:
            s = s.replace("(" + c + ")", "(" + w + ")").replace("(" + b + ")", "(" + w + ")").replace("(" + a + ")", "(" + w + ")")
    for old, new, count in edits:
        if count < 0:  # put back: only when present
            s = s.replace(old, new)
            continue
        if new in s:
            continue  # already patched (the script may run again on the same translation)
        n = s.count(old)
        assert n == count, (name, old[:50], n)
        s = s.replace(old, new)
    for line in DECL.splitlines(keepends=True):
        if line not in s:
            i = s.index('#include "ps2_runtime.h"\n') + len('#include "ps2_runtime.h"\n')
            s = s[:i] + line + s[i:]
    if s == before:
        print("widescreen: already in", name)
        continue
    p.write_text(s, encoding="utf-8")
    print("widescreen: patched", name)
