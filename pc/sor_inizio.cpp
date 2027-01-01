// The start screen (11/12/2026, test version): the first thing the game window shows, before the game reads the
// disc. A picture of Shadow of Rome under a dark red band across it (the launcher's colours) holding the project's
// logo, and four choices: START lets the game go on exactly as before, EXIT closes it, SETTINGS and MODS are not made
// yet. It replaces, step by step, the separate launcher (ShadowOfRome.exe), the only file of the package antivirus
// programs flag (false alarms on a small C# program that starts another program). The chosen choice sits on a
// see-through bar of the band's red, from the band to near the right edge, its right end slanted like the band,
// with a thin frame of the band's line colour inside it.
//
// On only for tests: a file "start-screen.on" beside the game, or SOR_START_SCREEN=1 (SOR_START_SCREEN=0 = off).
// Skipped when the window is hidden (test runs), unless a photo is asked:
//   SOR_START_SCREEN_PHOTO=<file.png> [SOR_START_SCREEN_SIZE=2560x1080]: the screen drawn once into that file at that
//   size, then the game closes (a picture for checking the look without opening the window).
//
// The look is in "start-screen.ini" beside the game: numbers the player (the author, for now) changes himself, read
// again within a second of a save. Positions and sizes are in percent of the window, so one set of numbers holds at
// every screen shape. The keys are listed in kDefaultIni below; a missing file is written with those values.
//
// Keys: arrows / W S / D-pad / left stick to choose, Enter, Space, A (cross) or Start to confirm, the mouse to point
// and click, F11 or Alt+Enter for full screen. EXIT, or closing the window here, closes the game (main_sor.cpp).

#include "raylib.h"
#include "sor_settings.h"
const char *sorVersione(); // sor_azioni.cpp
#include "sor_menutasti.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

void sorSchermoIntero(void *finestra); // sor_profilo.cpp: full screen / window
bool sorDiscoEDiretto();                       // sor_disco.cpp: started with no arguments (no launcher)
int sorDiscoScegli(std::string &msg);          // sor_disco.cpp: the disc at START (0 here, 1 the other program, -1 msg)
bool sorDiscoPassa(std::string &msg);          // sor_disco.cpp: start the other disc's program
int sorDiscoInserisci(std::string &msg);       // sor_disco.cpp: INSERT DISC (0/1 the disc, -1 msg)
std::string sorDiscoInserito();                // sor_disco.cpp: "EUROPEAN DISC", "AMERICAN DISC" or "" (none)
bool sorDiscoVerificabile();
int sorDiscoVerifica(std::string &msg);
int sorDiscoInstalla(std::string &msg);        // sor_disco.cpp: INSTALL the European disc (0 installed, -1 msg)

// Only the background goes through this pass. Keep the 4:3 crop, use its own
// edge for a widening, trilinearly filtered extension, then draw the UI normally.
static Shader sideShader{};
static int sideUniform = -1;
static bool sideTried = false;
void sorMenuPicture(const Texture2D *picture, float w, float h, float focusX, float focusY, const char *page)
{
    if (w <= 0 || h <= 0) return;
    const bool wide = w > h * (4.0f / 3.0f) + 0.5f;
    const bool valid = picture && picture->id && picture->width && picture->height;
    if (valid && wide && !sideTried)
    {
        sideTried = true;
        sideShader = LoadShaderFromMemory(nullptr, R"glsl(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 crop;
out vec4 finalColor;
void main() {
    float x = (fragTexCoord.x - 0.5) * crop.z;
    float d = max(abs(x) - 0.5, 0.0);
    // Continue into real scenery outside the crop. Reflect at the texture
    // boundary for narrow pictures, never hold a single column across a side.
    float u = crop.x + (x + 0.5) * crop.y;
    u = 1.0 - abs(mod(u, 2.0) - 1.0);
    vec2 uv = vec2(u, fragTexCoord.y);
    float fade = smoothstep(0.0, 0.5 * (crop.z - 1.0), d);
    float blur = smoothstep(0.0, 0.055, d);
    float lod = crop.w + blur * (4.5 + 2.0 * fade);
    vec4 c = textureLod(texture0, uv, lod);
    finalColor = vec4(c.rgb * (1.0 - 0.9 * fade), c.a) * fragColor;
})glsl");
        sideUniform = GetShaderLocation(sideShader, "crop");
    }
    const bool blur = valid && wide && sideUniform >= 0;
    static std::string last;
    const char *why = !valid ? "missing background" : !wide ? "original aspect" :
                      blur ? "filtered edge" : "shader unavailable; original cover";
    const std::string line = std::string(page) + ": " + why;
    if (line != last) { std::printf("[sor] wide menu: %s\n", line.c_str()); last = line; }
    if (!valid) return;
    const float tw = float(picture->width), th = float(picture->height);
    const float centre = blur ? h * (4.0f / 3.0f) : w;
    const float scale = std::max(centre / tw, h / th);
    const float vw = centre / scale, vh = h / scale;
    Rectangle src{(tw - vw) * (std::clamp(focusX, 0.0f, 100.0f) / 100.0f),
                  (th - vh) * (std::clamp(focusY, 0.0f, 100.0f) / 100.0f), vw, vh};
    if (blur)
    {
        const float crop[] = {src.x / tw, vw / tw, w / centre, std::max(0.0f, -std::log2(scale))};
        src.x = 0; src.width = tw;
        BeginShaderMode(sideShader);
        SetShaderValue(sideShader, sideUniform, crop, SHADER_UNIFORM_VEC4);
    }
    DrawTexturePro(*picture, src, Rectangle{0, 0, w, h}, Vector2{0, 0}, 0.0f, WHITE);
    if (blur) EndShaderMode();
}

// The picture of the column look (start screen, SETTINGS, MODS): all of it when it is as wide as the window, else with
// the soft sides of sorMenuPicture; brighten = 0 as it is, 100 twice as bright.
void sorColumnPicture(const Texture2D *picture, float w, float h, float focusX, float focusY, float brighten, const char *page)
{
    if (!picture || !picture->id || w <= 0 || h <= 0)
        return;
    const float tw = static_cast<float>(picture->width), th = static_cast<float>(picture->height);
    if (tw * h < w * th * 0.98f)
    {
        sorMenuPicture(picture, w, h, focusX, focusY, page);
        return;
    }
    const float scale = std::max(w / tw, h / th), vw = w / scale, vh = h / scale;
    const Rectangle src{(tw - vw) * std::clamp(focusX, 0.0f, 100.0f) / 100.0f, (th - vh) * std::clamp(focusY, 0.0f, 100.0f) / 100.0f, vw, vh};
    DrawTexturePro(*picture, src, Rectangle{0, 0, w, h}, Vector2{0, 0}, 0.0f, WHITE);
    if (const unsigned char add = static_cast<unsigned char>(255.0f * std::clamp(brighten, 0.0f, 100.0f) / 100.0f))
    {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawTexturePro(*picture, src, Rectangle{0, 0, w, h}, Vector2{0, 0}, 0.0f, Color{add, add, add, 255});
        EndBlendMode();
    }
}

namespace
{
    const char *const kIniName = "start-screen.ini";

    // The city's keys: in kDefaultIni, and added to an older start-screen.ini that lacks them (addKeys).
#define SOR_SKYLINE_INI                                                                                            \
    "; Rome in black at the bottom of the band, against a red glow (the launcher's city): the Colosseum on the\n" \
    "; left, then houses up to the band's edge line, where they stop. The Colosseum's height in percent of the\n" \
    "; window's height (0 = no city); it is made smaller when the band is too narrow for it.\n"                   \
    "skyline = 20\n"                                                                                               \
    "; Where the Colosseum starts: x in percent of the window's width, from the band's left edge.\n"              \
    "skyline_x = 1\n"                                                                                              \
    "; The red glow behind the city, as if Rome burned far away: 0 = none, 100 = strongest.\n"                    \
    "skyline_glow = 30\n"

#define SOR_STYLE_INI                                                                                              \
    "; The menu's look: column = the whole picture with everything on the left; band = the slanted band, which\n"  \
    "; uses the band_, skyline, logo_, menu_ and hover_ numbers of this file (column does not).\n"                \
    "style = column\n"                                                                                             \
    "; column: the letters of the big words, and a brighter picture (0 = as it is, 100 = twice as bright).\n"      \
    "menu_font = resources/fonts/Cinzel-SemiBold.ttf\n"                                                            \
    "brighten = 28\n"

    const char *const kDefaultIni =
        "; Start screen of Shadow of Rome (test version).\n"
        "; Change a number and save (Ctrl+S): the open game shows the change within a second.\n"
        "; Positions and sizes are in percent of the window: x 0 = left edge, 50 = middle, 100 = right edge;\n"
        "; y 0 = top, 100 = bottom. Sizes are in percent of the window's height.\n"
        "\n"
        SOR_STYLE_INI
        "\n"
        "; The picture behind, a PNG beside the game. It fills the whole window; what does not fit is cut.\n"
        "background = start-screen.png\n"
        "; Which part of the picture stays in view when it is cut: 0 = its left (top) edge, 100 = its right (bottom) edge.\n"
        "background_x = 50\n"
        "background_y = 50\n"
        "; Darker picture, so the words read well: 0 = as it is, 100 = black.\n"
        "darken = 20\n"
        "\n"
        "; The band across the picture. Each of its two edges is a slanted line, given by where it meets the top and\n"
        "; the bottom of the window (x in percent; below 0 = past the left edge, so the band starts at the edge).\n"
        "band_left_top = -5\n"
        "band_left_bottom = -5\n"
        "band_right_top = 47\n"
        "band_right_bottom = 35\n"
        "; Its colours, red green blue from 0 to 255, at the top and at the bottom (the launcher's dark red).\n"
        "band_color_top = 24 10 8\n"
        "band_color_bottom = 5 4 4\n"
        "; 100 = the picture does not show through, 0 = no band.\n"
        "band_opacity = 92\n"
        "; The thin line along its edges, in percent of the window's height (0 = none), and its colour.\n"
        "band_line = 0.25\n"
        "band_line_color = 150 120 70\n"
        "\n"
        SOR_SKYLINE_INI
        "\n"
        "; The logo, a PNG beside the game (the launcher's logo.png), inside the band. Without the file the name is\n"
        "; written in letters instead.\n"
        "logo = logo.png\n"
        "logo_x = 20\n"
        "logo_y = 42\n"
        "; Its height. It is made smaller when the band is too narrow for it.\n"
        "logo_size = 45\n"
        "\n"
        "; A title in letters too, if wanted (the logo already has the name). Empty (title =) = none.\n"
        "title =\n"
        "title_x = 50\n"
        "title_y = 20\n"
        "title_size = 10\n"
        "; Space between the letters, in percent of the letters' size.\n"
        "title_spacing = 8\n"
        "\n"
        "; START, SETTINGS, MODS and EXIT, one under the other.\n"
        "menu_x = 72\n"
        "menu_y = 50\n"
        "menu_size = 5\n"
        "; From one choice to the next, in percent of the window's height.\n"
        "menu_gap = 8\n"
        "\n"
        "; The bar behind the chosen choice (under the mouse, or picked with the keys): from the band to near the\n"
        "; right edge, its right end slanted like the band. Its height in percent of the window's height (0 = no bar).\n"
        "hover_height = 7\n"
        "; Where it ends on the right, x in percent (at its middle).\n"
        "hover_end = 96\n"
        "; Its colour, red green blue from 0 to 255 (the launcher's dark red), and how solid: 100 = not see-through.\n"
        "hover_color = 24 10 8\n"
        "hover_opacity = 75\n"
        "; A thin line under the chosen word too: 1 = yes, 0 = no.\n"
        "underline = 0\n"
        "; A thin frame inside the bar, the colour of the band's line, away from all its edges: its thickness and its\n"
        "; distance from the edges, in percent of the window's height (hover_frame = 0: no frame).\n"
        "hover_frame = 0.2\n"
        "hover_frame_gap = 0.8\n"
        "hover_frame_color = 150 120 70\n"
        "\n"
        "; The letters: any TTF or OTF file (a path from the game folder, or a full path).\n"
        "font = resources/fonts/Roboto-Regular.ttf\n";

    struct Look
    {
        bool column = true;
        float brighten = 28.0f;
        std::string menuFont = "resources/fonts/Cinzel-SemiBold.ttf";
        std::string background = "start-screen.png";
        float backgroundX = 50.0f, backgroundY = 50.0f, darken = 20.0f;
        float bandLeftTop = -5.0f, bandLeftBottom = -5.0f, bandRightTop = 47.0f, bandRightBottom = 35.0f;
        Color bandTop{24, 10, 8, 255}, bandBottom{5, 4, 4, 255};
        float bandOpacity = 92.0f, bandLine = 0.25f;
        Color bandLineColor{150, 120, 70, 255};
        float skyline = 20.0f, skylineX = 1.0f, skylineGlow = 30.0f; // the city at the bottom of the band
        std::string logo = "logo.png";
        float logoX = 20.0f, logoY = 42.0f, logoSize = 45.0f;
        std::string title;
        float titleX = 50.0f, titleY = 20.0f, titleSize = 10.0f, titleSpacing = 8.0f;
        float menuX = 72.0f, menuY = 50.0f, menuSize = 5.0f, menuGap = 8.0f;
        float hoverHeight = 7.0f, hoverEnd = 96.0f, hoverOpacity = 75.0f;
        Color hoverColor{24, 10, 8, 255};
        bool underline = false;
        float hoverFrame = 0.2f, hoverFrameGap = 0.8f;
        Color hoverFrameColor{150, 120, 70, 255};
        std::string font = "resources/fonts/Roboto-Regular.ttf";
    };

    const char *const kItems[] = {"START", "SETTINGS", "MODS", "EXIT"};
    const int kItemCount = 4;

    std::string g_dir; // the game folder, with its last separator

    std::string inGameFolder(const std::string &path)
    {
        if (path.size() > 1 && (path[1] == ':' || path[0] == '\\' || path[0] == '/'))
            return path;
        return g_dir + path;
    }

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

    Look readLook()
    {
        Look l;
        FILE *f = std::fopen(inGameFolder(kIniName).c_str(), "r");
        if (!f)
            return l;
        char line[512];
        while (std::fgets(line, sizeof line, f))
        {
            std::string s = line;
            if (const size_t semi = s.find(';'); semi != std::string::npos)
                s.erase(semi);
            const size_t eq = s.find('=');
            if (eq == std::string::npos)
                continue;
            const std::string k = trim(s.substr(0, eq)), v = trim(s.substr(eq + 1));
            const float n = static_cast<float>(std::atof(v.c_str()));
            if (k == "style") l.column = v != "band";
            else if (k == "menu_font") l.menuFont = v;
            else if (k == "brighten") l.brighten = n;
            else if (k == "background") l.background = v;
            else if (k == "background_x") l.backgroundX = n;
            else if (k == "background_y") l.backgroundY = n;
            else if (k == "darken") l.darken = n;
            else if (k == "band_left_top") l.bandLeftTop = n;
            else if (k == "band_left_bottom") l.bandLeftBottom = n;
            else if (k == "band_right_top") l.bandRightTop = n;
            else if (k == "band_right_bottom") l.bandRightBottom = n;
            else if (k == "band_color_top") l.bandTop = colour(v, l.bandTop);
            else if (k == "band_color_bottom") l.bandBottom = colour(v, l.bandBottom);
            else if (k == "band_opacity") l.bandOpacity = n;
            else if (k == "band_line") l.bandLine = n;
            else if (k == "band_line_color") l.bandLineColor = colour(v, l.bandLineColor);
            else if (k == "skyline") l.skyline = n;
            else if (k == "skyline_x") l.skylineX = n;
            else if (k == "skyline_glow") l.skylineGlow = n;
            else if (k == "logo") l.logo = v;
            else if (k == "logo_x") l.logoX = n;
            else if (k == "logo_y") l.logoY = n;
            else if (k == "logo_size") l.logoSize = n;
            else if (k == "title") l.title = v;
            else if (k == "title_x") l.titleX = n;
            else if (k == "title_y") l.titleY = n;
            else if (k == "title_size") l.titleSize = n;
            else if (k == "title_spacing") l.titleSpacing = n;
            else if (k == "menu_x") l.menuX = n;
            else if (k == "menu_y") l.menuY = n;
            else if (k == "menu_size") l.menuSize = n;
            else if (k == "menu_gap") l.menuGap = n;
            else if (k == "hover_height") l.hoverHeight = n;
            else if (k == "hover_end") l.hoverEnd = n;
            else if (k == "hover_color") l.hoverColor = colour(v, l.hoverColor);
            else if (k == "hover_opacity") l.hoverOpacity = n;
            else if (k == "underline") l.underline = n != 0.0f;
            else if (k == "hover_frame") l.hoverFrame = n;
            else if (k == "hover_frame_gap") l.hoverFrameGap = n;
            else if (k == "hover_frame_color") l.hoverFrameColor = colour(v, l.hoverFrameColor);
            else if (k == "font") l.font = v;
        }
        std::fclose(f);
        return l;
    }

    struct Screen
    {
        Look look;
        Texture2D background{}, logo{};
        bool hasBackground = false, hasLogo = false;
        std::string backgroundLoaded, logoLoaded;
        Font font{};
        bool hasFont = false;
        std::string fontLoaded;
        Font menuFont{}; // the column's big words
        bool hasMenuFont = false;
        std::string menuFontLoaded;
        std::filesystem::file_time_type iniSeen{};
        std::chrono::steady_clock::time_point lastCheck{};
        int selected = 0;
        const char *note = "";  // "MODS: NOT READY YET" or what SETTINGS did, shown until noteUntil
        double noteUntil = 0.0;
        float glow[4] = {1.0f, 0.0f, 0.0f, 0.0f}; // how much of each choice's bar shows (it fades in and out)
        // INSERT DISC / CHANGE DISC on the left under the logo (only when the game started by itself, as the package
        // does): s.selected == kDiscItem when chosen. START stays dark and cannot be chosen until a disc is in.
        bool discButton = false;
        std::string disc; // "EUROPEAN DISC", "AMERICAN DISC", "EUROPEAN DISC - INSTALLED" or "" (none)
        float discGlow = 0.0f;
        bool startOff() const { return discButton && disc.empty(); }
        // INSTALL under the disc's name: offered while the European disc is in and not installed (s.selected ==
        // kInstallItem when chosen). Installed, START plays from the installed files.
        float installGlow = 0.0f;
        bool verify = false;
        bool installOffered() const { return discButton && (verify || disc == "EUROPEAN DISC" || disc == "AMERICAN DISC"); }
    };
    const int kDiscItem = 4, kInstallItem = 5;

    // A PNG from the game folder, loaded again only when its name changes.
    void loadPicture(Texture2D &tex, bool &has, std::string &loaded, const std::string &name, const char *what)
    {
        const std::string path = inGameFolder(name);
        if (path == loaded)
            return;
        if (has)
            UnloadTexture(tex);
        has = false;
        loaded = path;
        if (!name.empty() && FileExists(path.c_str()))
        {
            tex = LoadTexture(path.c_str());
            has = tex.id != 0;
            if (has)
            {
                GenTextureMipmaps(&tex);
                SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            }
        }
        std::printf("[sor] start screen: %s %s %s\n", what, name.c_str(), has ? "loaded" : "NOT FOUND");
    }

    void loadLetters(Font &font, bool &has, std::string &loaded, const std::string &name, const char *instead)
    {
        const std::string ft = inGameFolder(name);
        if (ft == loaded)
            return;
        if (has)
            UnloadFont(font);
        has = false;
        loaded = ft;
        if (FileExists(ft.c_str()))
        {
            font = LoadFontEx(ft.c_str(), 192, nullptr, 0);
            has = font.texture.id != 0 && font.glyphCount > 0;
            if (has)
            {
                GenTextureMipmaps(&font.texture);
                SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
            }
        }
        if (has)
            std::printf("[sor] start screen: letters %s loaded\n", name.c_str());
        else
            std::printf("[sor] start screen: letters %s NOT FOUND (%s instead)\n", name.c_str(), instead);
    }

    void loadAssets(Screen &s)
    {
        loadPicture(s.background, s.hasBackground, s.backgroundLoaded, s.look.background, "picture");
        loadPicture(s.logo, s.hasLogo, s.logoLoaded, s.look.logo, "logo");
        loadLetters(s.font, s.hasFont, s.fontLoaded, s.look.font, "raylib's small letters");
        loadLetters(s.menuFont, s.hasMenuFont, s.menuFontLoaded, s.look.menuFont, "the other letters");
        std::fflush(stdout);
    }

    // Keys added later (the city's skyline..., the style) put into an older start-screen.ini that lacks them, so they can
    // be tuned too. key = how their first line starts.
    void addKeys(const std::string &path, const char *key, const char *lines)
    {
        FILE *f = std::fopen(path.c_str(), "r");
        if (!f)
            return;
        bool has = false, empty = true;
        char line[512];
        while (std::fgets(line, sizeof line, f))
        {
            empty = false;
            // A partial style block already has user values. Appending all
            // defaults would override them (readLook takes the last value).
            const std::string s = trim(line);
            const auto eq = s.find('=');
            const std::string field = trim(s.substr(0, eq));
            if (s.rfind(key, 0) == 0 || (std::string(key) == "style" && eq != std::string::npos &&
                                         (field == "menu_font" || field == "brighten")))
                has = true;
        }
        std::fclose(f);
        if (has || empty)
            return;
        if (FILE *a = std::fopen(path.c_str(), "a"))
        {
            std::fputs("\n", a);
            std::fputs(lines, a);
            std::fclose(a);
            std::printf("[sor] start screen: the keys %s... added to %s\n", key, kIniName);
        }
    }

    // start-screen.ini read again within a second of a save (written with the defaults when missing).
    void checkIni(Screen &s, bool force)
    {
        const auto now = std::chrono::steady_clock::now();
        if (!force && now - s.lastCheck < std::chrono::milliseconds(500))
            return;
        s.lastCheck = now;
        const std::string path = inGameFolder(kIniName);
        std::error_code ec;
        if (!std::filesystem::exists(path, ec))
        {
            if (FILE *f = std::fopen(path.c_str(), "w"))
            {
                std::fputs(kDefaultIni, f);
                std::fclose(f);
                std::printf("[sor] start screen: %s written with the first values\n", kIniName);
            }
        }
        const auto when = std::filesystem::last_write_time(path, ec);
        if (!force && (ec || when == s.iniSeen))
            return;
        if (!ec)
            s.iniSeen = when;
        addKeys(path, "skyline", SOR_SKYLINE_INI);
        addKeys(path, "style", SOR_STYLE_INI);
        s.look = readLook();
        std::printf("[sor] start screen: %s read (band %.0f..%.0f, logo y %.1f size %.1f, menu x %.1f y %.1f size %.1f gap %.1f)\n",
                    kIniName, s.look.bandRightTop, s.look.bandRightBottom, s.look.logoY, s.look.logoSize, s.look.menuX,
                    s.look.menuY, s.look.menuSize, s.look.menuGap);
        loadAssets(s);
    }

    Vector2 measure(const Screen &s, const char *text, float size, float spacing)
    {
        if (s.hasFont)
            return MeasureTextEx(s.font, text, size, spacing);
        return MeasureTextEx(GetFontDefault(), text, size, spacing);
    }

    void text(const Screen &s, const char *t, Vector2 at, float size, float spacing, Color c)
    {
        const Font &f = s.hasFont ? s.font : GetFontDefault();
        const float off = std::max(1.0f, size * 0.035f);
        DrawTextEx(f, t, Vector2{at.x + off, at.y + off}, size, spacing, Color{0, 0, 0, static_cast<unsigned char>(c.a * 0.7f)});
        DrawTextEx(f, t, at, size, spacing, c);
    }

    // Where each choice sits (for the mouse and the drawing).
    Rectangle itemBox(const Screen &s, int i, float w, float h)
    {
        const float size = h * s.look.menuSize / 100.0f;
        const float spacing = size * 0.12f;
        const Vector2 m = measure(s, kItems[i], size, spacing);
        const float cx = w * s.look.menuX / 100.0f;
        const float y = h * (s.look.menuY + s.look.menuGap * i) / 100.0f - m.y * 0.5f;
        return Rectangle{cx - m.x * 0.5f, y, m.x, m.y};
    }

    // The band's two edges at height y, in pixels.
    void bandEdges(const Look &l, float w, float h, float y, float &left, float &right)
    {
        const float t = h > 0.0f ? y / h : 0.0f;
        left = w * (l.bandLeftTop + (l.bandLeftBottom - l.bandLeftTop) * t) / 100.0f;
        right = w * (l.bandRightTop + (l.bandRightBottom - l.bandRightTop) * t) / 100.0f;
    }

    // The bar behind choice i: its corners top-left, bottom-left, bottom-right, top-right. It starts on the band's
    // edge and its right end leans as much as that edge does. False = no bar (hover_height 0, or no room).
    bool hoverBar(const Screen &s, int i, float w, float h, Vector2 q[4])
    {
        const Look &l = s.look;
        if (l.hoverHeight <= 0.0f || h <= 0.0f)
            return false;
        const float yc = h * (l.menuY + l.menuGap * i) / 100.0f;
        const float half = h * l.hoverHeight / 200.0f;
        const float y0 = yc - half, y1 = yc + half;
        float l0, r0, l1, r1;
        bandEdges(l, w, h, y0, l0, r0);
        bandEdges(l, w, h, y1, l1, r1);
        const float lean = w * (l.bandRightBottom - l.bandRightTop) / (100.0f * h); // pixels across per pixel down
        const float end = w * l.hoverEnd / 100.0f;
        const float e0 = end + lean * (y0 - yc), e1 = end + lean * (y1 - yc);
        const float s0 = std::max(r0, 0.0f), s1 = std::max(r1, 0.0f);
        if (e0 <= s0 || e1 <= s1)
            return false;
        q[0] = Vector2{s0, y0};
        q[1] = Vector2{s1, y1};
        q[2] = Vector2{e1, y1};
        q[3] = Vector2{e0, y0};
        return true;
    }

    bool insideBar(const Vector2 q[4], Vector2 p)
    {
        if (p.y < q[0].y || p.y > q[1].y)
            return false;
        const float t = (p.y - q[0].y) / std::max(0.001f, q[1].y - q[0].y);
        const float left = q[0].x + (q[1].x - q[0].x) * t, right = q[3].x + (q[2].x - q[3].x) * t;
        return p.x >= left && p.x <= right;
    }

    // The bar's outline moved inwards by d pixels on every side (the slanted ends stay slanted). False = no room.
    bool insetBar(const Vector2 q[4], float d, Vector2 o[4])
    {
        const float hy = q[1].y - q[0].y;
        if (hy <= 2.0f * d)
            return false;
        const float ll = (q[1].x - q[0].x) / hy, lr = (q[2].x - q[3].x) / hy; // pixels across per pixel down
        const float kl = d * std::sqrt(1.0f + ll * ll), kr = d * std::sqrt(1.0f + lr * lr);
        const float y0 = q[0].y + d, y1 = q[1].y - d;
        o[0] = Vector2{q[0].x + ll * d + kl, y0};
        o[1] = Vector2{q[0].x + ll * (y1 - q[0].y) + kl, y1};
        o[2] = Vector2{q[3].x + lr * (y1 - q[3].y) - kr, y1};
        o[3] = Vector2{q[3].x + lr * d - kr, y0};
        return o[3].x > o[0].x && o[2].x > o[1].x;
    }

    // A filled triangle whatever the order of its corners (raylib draws only one winding).
    void tri(Vector2 a, Vector2 b, Vector2 c, Color col)
    {
        if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0.0f)
            std::swap(b, c);
        DrawTriangle(a, b, c, col);
    }

    unsigned char mix(unsigned char a, unsigned char b, float t)
    {
        return static_cast<unsigned char>(a + (b - a) * t + 0.5f);
    }

    void drawBand(const Screen &s, float w, float h)
    {
        const Look &l = s.look;
        const float opacity = std::clamp(l.bandOpacity, 0.0f, 100.0f) / 100.0f;
        if (opacity > 0.0f)
        {
            const int slices = 64; // the colour goes from the top one to the bottom one in thin slices
            for (int i = 0; i < slices; ++i)
            {
                const float y0 = h * i / slices, y1 = h * (i + 1) / slices;
                float l0, r0, l1, r1;
                bandEdges(l, w, h, y0, l0, r0);
                bandEdges(l, w, h, y1, l1, r1);
                const float t = (i + 0.5f) / slices;
                const Color c{mix(l.bandTop.r, l.bandBottom.r, t), mix(l.bandTop.g, l.bandBottom.g, t),
                              mix(l.bandTop.b, l.bandBottom.b, t), static_cast<unsigned char>(255 * opacity)};
                DrawTriangle(Vector2{l0, y0}, Vector2{l1, y1}, Vector2{r1, y1}, c);
                DrawTriangle(Vector2{l0, y0}, Vector2{r1, y1}, Vector2{r0, y0}, c);
            }
        }
        if (l.bandLine > 0.0f)
        {
            const float thick = std::max(1.0f, h * l.bandLine / 100.0f);
            float lt, rt, lb, rb;
            bandEdges(l, w, h, 0.0f, lt, rt);
            bandEdges(l, w, h, h, lb, rb);
            DrawLineEx(Vector2{rt, 0.0f}, Vector2{rb, h}, thick, l.bandLineColor);
            if (lt > 0.0f || lb > 0.0f)
                DrawLineEx(Vector2{lt, 0.0f}, Vector2{lb, h}, thick, l.bandLineColor);
        }
    }

    // The logo inside the band, made smaller when the band is too narrow for it; without logo.png, the name in
    // letters (as the launcher does).
    void drawLogo(const Screen &s, float w, float h)
    {
        const Look &l = s.look;
        const float cy = h * l.logoY / 100.0f;
        float left, right;
        bandEdges(l, w, h, cy, left, right);
        left = std::max(left, 0.0f);
        right = std::min(right, w);
        const float room = std::max(0.0f, (right - left) * 0.9f);
        float cx = w * l.logoX / 100.0f;
        if (s.hasLogo)
        {
            const float tw = static_cast<float>(s.logo.width), th = static_cast<float>(s.logo.height);
            float lh = h * l.logoSize / 100.0f, lw = lh * tw / th;
            if (lw > room && room > 0.0f)
            {
                lw = room;
                lh = lw * th / tw;
            }
            cx = std::clamp(cx, left + lw * 0.5f, std::max(left + lw * 0.5f, right - lw * 0.5f));
            DrawTexturePro(s.logo, Rectangle{0, 0, tw, th}, Rectangle{cx - lw * 0.5f, cy - lh * 0.5f, lw, lh},
                           Vector2{0, 0}, 0.0f, WHITE);
            return;
        }
        const char *name = "SHADOW OF ROME";
        float size = h * 0.07f;
        Vector2 m = measure(s, name, size, size * 0.08f);
        if (m.x > room && room > 0.0f)
        {
            size *= room / m.x;
            m = measure(s, name, size, size * 0.08f);
        }
        cx = std::clamp(cx, left + m.x * 0.5f, std::max(left + m.x * 0.5f, right - m.x * 0.5f));
        text(s, name, Vector2{cx - m.x * 0.5f, cy - m.y * 0.5f}, size, size * 0.08f, Color{201, 162, 92, 255});
    }

    // INSERT DISC / CHANGE DISC under the logo: a disc drawn beside the words, on a plate of the bar's red that always
    // shows (it is a button) and shows more when chosen or under the mouse; under it, once a disc is in, a tick and
    // which disc. Its box (for the mouse) comes back in *box; paint false = only the box.
    void drawDisc(const Screen &s, float w, float h, Rectangle *box, bool paint)
    {
        const Look &l = s.look;
        const float size = h * l.menuSize / 100.0f * 0.62f;
        const char *word = s.disc.empty() ? "INSERT DISC" : "CHANGE DISC";
        const Vector2 m = measure(s, word, size, size * 0.12f);
        const float icon = size * 1.15f, pad = size * 0.45f;
        const float bw = pad + icon + pad * 0.8f + m.x + pad, bh = std::max(icon, m.y) + pad * 1.1f;
        const float edge = h * 0.02f;
        const float cx = std::clamp(w * l.logoX / 100.0f, bw * 0.5f + edge, std::max(bw * 0.5f + edge, w - bw * 0.5f - edge));
        const Rectangle b{cx - bw * 0.5f, h * (l.logoY + l.logoSize * 0.5f + 3.0f) / 100.0f, bw, bh};
        if (box)
            *box = b;
        if (!paint)
            return;
        const float g = std::clamp(s.discGlow, 0.0f, 1.0f);
        const float op = std::clamp(l.hoverOpacity, 0.0f, 100.0f) / 100.0f;
        DrawRectangleRec(b, Color{l.hoverColor.r, l.hoverColor.g, l.hoverColor.b, static_cast<unsigned char>(255 * op * (0.55f + 0.45f * g))});
        const float thick = std::max(1.0f, h * std::max(l.hoverFrame, 0.1f) / 100.0f);
        DrawRectangleLinesEx(b, thick, Color{l.hoverFrameColor.r, l.hoverFrameColor.g, l.hoverFrameColor.b,
                                             static_cast<unsigned char>(120 + 135 * g)});
        // the disc: a gold rim, silver, a gleam, the hole
        const Vector2 c{b.x + pad + icon * 0.5f, b.y + bh * 0.5f};
        const float r = icon * 0.5f;
        DrawCircleV(c, r, Color{230, 200, 140, 255});
        DrawCircleV(c, r * 0.88f, Color{190, 192, 200, 255});
        DrawRing(c, r * 0.5f, r * 0.72f, 200.0f, 290.0f, 24, Color{250, 250, 255, 210});
        DrawCircleV(c, r * 0.3f, Color{140, 140, 150, 255});
        DrawCircleV(c, r * 0.15f, Color{24, 10, 8, 255});
        const Color tc = g > 0.5f ? Color{255, 250, 240, 255} : Color{230, 220, 205, 235};
        text(s, word, Vector2{b.x + pad + icon + pad * 0.8f, b.y + (bh - m.y) * 0.5f}, size, size * 0.12f, tc);
        if (s.disc.empty())
            return;
        // the tick and the disc's name under the button
        const float ts = size * 0.8f;
        const Vector2 tm = measure(s, s.disc.c_str(), ts, ts * 0.12f);
        const float tw = ts * 1.3f + tm.x, tx = cx - tw * 0.5f, ty = b.y + bh + ts * 0.6f;
        const float lw = std::max(2.0f, ts * 0.14f);
        const Color green{120, 200, 110, 255};
        DrawLineEx(Vector2{tx, ty + ts * 0.5f}, Vector2{tx + ts * 0.32f, ty + ts * 0.82f}, lw, green);
        DrawLineEx(Vector2{tx + ts * 0.32f, ty + ts * 0.82f}, Vector2{tx + ts * 0.9f, ty + ts * 0.12f}, lw, green);
        text(s, s.disc.c_str(), Vector2{tx + ts * 1.3f, ty + (ts - tm.y) * 0.5f}, ts, ts * 0.12f, Color{235, 225, 210, 255});
    }

    // INSTALL under the disc's name (only when s.installOffered()): the disc button's plate, with an arrow into a tray.
    // Its box (for the mouse) comes back in *box; paint false = only the box.
    void drawInstall(const Screen &s, float w, float h, Rectangle *box, bool paint)
    {
        Rectangle disc{};
        drawDisc(s, w, h, &disc, false);
        const Look &l = s.look;
        const float size = h * l.menuSize / 100.0f * 0.62f;
        const char *word = s.verify ? "VERIFY" : "INSTALL";
        const Vector2 m = measure(s, word, size, size * 0.12f);
        const float icon = size * 1.15f, pad = size * 0.45f;
        const float bw = pad + icon + pad * 0.8f + m.x + pad, bh = std::max(icon, m.y) + pad * 1.1f;
        const float ts = size * 0.8f; // the disc's name line between the two buttons (drawDisc)
        const Rectangle b{disc.x + disc.width * 0.5f - bw * 0.5f, disc.y + disc.height + ts * 2.3f, bw, bh};
        if (box)
            *box = b;
        if (!paint)
            return;
        const float g = std::clamp(s.installGlow, 0.0f, 1.0f);
        const float op = std::clamp(l.hoverOpacity, 0.0f, 100.0f) / 100.0f;
        DrawRectangleRec(b, Color{l.hoverColor.r, l.hoverColor.g, l.hoverColor.b, static_cast<unsigned char>(255 * op * (0.55f + 0.45f * g))});
        const float thick = std::max(1.0f, h * std::max(l.hoverFrame, 0.1f) / 100.0f);
        DrawRectangleLinesEx(b, thick, Color{l.hoverFrameColor.r, l.hoverFrameColor.g, l.hoverFrameColor.b,
                                             static_cast<unsigned char>(120 + 135 * g)});
        // the icon: a gold arrow down into a silver tray
        const Vector2 c{b.x + pad + icon * 0.5f, b.y + bh * 0.5f};
        const float r = icon * 0.5f, lw = std::max(2.0f, r * 0.2f);
        const Color gold{230, 200, 140, 255}, silver{190, 192, 200, 255};
        if (s.verify) {
            const Vector2 mid{c.x - r * 0.25f, c.y + r * 0.6f};
            DrawLineEx(Vector2{c.x - r * 0.9f,c.y}, mid, lw, gold);
            DrawLineEx(mid, Vector2{c.x + r * 0.85f,c.y - r * 0.7f}, lw, gold);
        } else {
            DrawLineEx(Vector2{c.x - r * 0.85f, c.y + r * 0.3f}, Vector2{c.x - r * 0.85f, c.y + r * 0.85f}, lw, silver);
            DrawLineEx(Vector2{c.x - r * 0.85f - lw * 0.5f, c.y + r * 0.85f}, Vector2{c.x + r * 0.85f + lw * 0.5f, c.y + r * 0.85f}, lw, silver);
            DrawLineEx(Vector2{c.x + r * 0.85f, c.y + r * 0.85f}, Vector2{c.x + r * 0.85f, c.y + r * 0.3f}, lw, silver);
            DrawLineEx(Vector2{c.x, c.y - r * 0.95f}, Vector2{c.x, c.y + r * 0.1f}, lw * 1.2f, gold);
            DrawTriangle(Vector2{c.x - r * 0.45f, c.y - r * 0.05f}, Vector2{c.x, c.y + r * 0.5f}, Vector2{c.x + r * 0.45f, c.y - r * 0.05f}, gold);
        }
        const Color tc = g > 0.5f ? Color{255, 250, 240, 255} : Color{230, 220, 205, 235};
        text(s, word, Vector2{b.x + pad + icon + pad * 0.8f, b.y + (bh - m.y) * 0.5f}, size, size * 0.12f, tc);
    }

    // ---- Rome in black at the bottom of the band: the launcher's PaintRome (9/11) in his layout of 15/12, the
    // Colosseum on the left and the houses to its right up to the band's edge line, where they are cut. Shapes are
    // in the launcher's units (its window was 540 high, the ground at its bottom); k = pixels per unit. ----

    // The Colosseum's top above the ground, dx units from its left end: the right part of the outer ring has
    // fallen, so the top steps down there (the launcher's ColTop).
    float colHeight(float dx)
    {
        if (dx < 145.0f)
            return 122.0f;
        if (dx < 170.0f)
            return 108.0f;
        if (dx < 200.0f)
            return 88.0f;
        if (dx < 225.0f)
            return 70.0f;
        return 54.0f;
    }

    // A convex shape, filled only where it lies left of the line x = e0 + (e1 - e0) * y / h (the band's right edge).
    void fillLeftOf(const std::vector<Vector2> &in, float e0, float e1, float h, Color c)
    {
        auto side = [&](Vector2 p) { return e0 + (e1 - e0) * p.y / h - p.x; }; // 0 or more = left of the line
        std::vector<Vector2> out;
        for (size_t i = 0; i < in.size(); ++i)
        {
            const Vector2 a = in[i], b = in[(i + 1) % in.size()];
            const float sa = side(a), sb = side(b);
            if (sa >= 0.0f)
                out.push_back(a);
            if ((sa >= 0.0f) != (sb >= 0.0f))
            {
                const float t = sa / (sa - sb);
                out.push_back(Vector2{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t});
            }
        }
        for (size_t i = 1; i + 1 < out.size(); ++i)
            tri(out[0], out[i], out[i + 1], c);
    }

    void drawCity(const Screen &s, float w, float h)
    {
        const Look &l = s.look;
        if (l.skyline <= 0.0f)
            return;
        float left, right, topLeft, topRight;
        bandEdges(l, w, h, h, left, right);
        bandEdges(l, w, h, 0.0f, topLeft, topRight);
        // the houses stop at the band's line, which stays whole on top of them
        const float inset = l.bandLine > 0.0f ? std::max(1.0f, h * l.bandLine / 100.0f) * 0.5f : 0.0f;
        const float e0 = topRight - inset, e1 = right - inset;
        const float x0 = std::max(left, 0.0f) + w * l.skylineX / 100.0f;
        const float room = e1 - x0;
        if (room <= 0.0f)
            return;
        // k: the Colosseum (122 units high, 255 wide) as high as skyline says, and at most 55% of the band's width
        const float k = std::min(h * l.skyline / 100.0f / 122.0f, room * 0.55f / 255.0f);
        if (k <= 0.0f)
            return;
        auto P = [&](float u, float up) { return Vector2{x0 + u * k, h - up * k}; }; // units across, above the ground
        auto box = [&](float u0, float u1, float up0, float up1, Color c) {
            fillLeftOf({P(u0, up1), P(u0, up0), P(u1, up0), P(u1, up1)}, e0, e1, h, c);
        };

        // the glow: half ellipses one inside the other, brightest behind the Colosseum, cut at the band's edge
        const float glow = std::clamp(l.skylineGlow, 0.0f, 100.0f) / 100.0f;
        if (glow > 0.0f)
        {
            const int layers = 48, points = 40;
            const float gx = x0 + 127.5f * k, rx = std::max(e1 - gx, 1.0f) * 1.3f, ry = 160.0f * k;
            const float each = 1.0f - std::pow(1.0f - std::min(glow, 0.95f), 1.0f / layers);
            const unsigned char a = static_cast<unsigned char>(std::clamp(each * 255.0f + 0.5f, 1.0f, 255.0f));
            std::vector<Vector2> e(points + 1);
            for (int i = 0; i < layers; ++i)
            {
                const float f = 1.0f - static_cast<float>(i) / layers;
                for (int j = 0; j <= points; ++j)
                {
                    const float t = 3.14159265f * (1.0f + static_cast<float>(j) / points); // left, over the top, right
                    e[j] = Vector2{gx + rx * f * std::cos(t), h + ry * f * std::sin(t)};
                }
                fillLeftOf(e, e0, e1, h, Color{200, 70, 20, a});
            }
        }

        // the houses: a fixed random row (the launcher drew Random(11)), now and then a pitched roof
        const Color city{6, 4, 4, 235}, colosseum{6, 4, 4, 245};
        unsigned int seed = 11u;
        auto rnd = [&seed]() {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>(seed >> 8) / 16777216.0f;
        };
        auto houses = [&](float u, float end) {
            for (int n = 0; u < end - 1.0f && n < 400; ++n)
            {
                const float wd = std::min(18.0f + rnd() * 34.0f, end - u), up = 22.0f + rnd() * 26.0f;
                const bool roof = rnd() < 0.15f;
                box(u, u + wd, 0.0f, up, city);
                if (roof)
                    fillLeftOf({P(u, up), P(u + wd, up), P(u + wd * 0.5f, up + 10.0f)}, e0, e1, h, city);
                u += wd;
            }
        };
        const float before = (x0 - std::max(left, 0.0f)) / k; // units left of the Colosseum
        if (before - 15.0f >= 18.0f)
            houses(-before, -15.0f);
        const float far = std::max(e1, e0 + (e1 - e0) * (h - 60.0f * k) / h); // where the band's edge is furthest right
        houses(265.0f, (far - x0) / k + 1.0f);

        // the Colosseum: its drum by steps (the right part lower), the two ends a little lower again
        const float steps[][2] = {{0, 6}, {6, 145}, {145, 170}, {170, 200}, {200, 225}, {225, 249}, {249, 255}};
        for (const auto &st : steps)
            box(st[0], st[1], 0.0f, colHeight(st[0]) - (st[0] < 6.0f || st[0] >= 249.0f ? 6.0f : 0.0f), colosseum);
        // three rows of round arches lit by the fire, and the cornice over each row
        const Color light{190, 80, 25, 120}, dim{160, 65, 20, 70}, cornice{200, 110, 50, 55};
        const float cx = 127.5f, rad = 127.5f;
        const float tierTop[3] = {104.0f, 74.0f, 44.0f}; // the arches' tops above the ground
        for (int t = 0; t < 3; ++t)
        {
            const float top = tierTop[t];
            for (int a = -7; a <= 7; ++a)
            {
                const float th = a * 0.2f, x = cx + rad * std::sin(th) * 0.96f, wd = 11.0f * std::cos(th);
                if (wd < 4.0f || colHeight(x) < top + 3.0f)
                    continue;
                std::vector<Vector2> arch;
                arch.push_back(P(x - wd * 0.5f, top - 20.0f));
                for (int j = 0; j <= 10; ++j) // the round top, left to right
                {
                    const float an = 3.14159265f * (1.0f - j / 10.0f);
                    arch.push_back(P(x + wd * 0.5f * std::cos(an), top - wd * 0.5f + wd * 0.5f * std::sin(an)));
                }
                arch.push_back(P(x + wd * 0.5f, top - 20.0f));
                fillLeftOf(arch, e0, e1, h, t == 2 ? dim : light);
            }
            float end = 3.0f; // the cornice runs while the wall stands above it
            while (end < 252.0f && colHeight(end) > top + 5.0f)
                end += 1.0f;
            if (end > 3.0f)
                box(3.0f, end, top + 2.8f, top + 4.0f, cornice);
        }
        for (int a = -7; a <= 2; a += 2) // small windows in the attic, on the standing part
        {
            const float x = cx + rad * std::sin(a * 0.2f) * 0.96f;
            if (colHeight(x) >= 120.0f)
                box(x - 2.5f, x + 2.5f, 110.0f, 116.0f, dim);
        }
    }

    // ---- style = column (the author's choice of 23/12/2026, draft A): no band, the whole picture, everything in one column
    // on the left over a soft shade. Sizes are in percent of the window's height, so it holds at every screen shape.
    // UP / DOWN go through START, SETTINGS, MODS, EXIT and the disc's row; LEFT / RIGHT between its two actions.
    const float kColX = 7.0f;

    Font menuFont(const Screen &s) { return s.hasMenuFont ? s.menuFont : s.hasFont ? s.font : GetFontDefault(); }

    Vector2 columnMeasure(const Screen &s, const char *t, float size) { return MeasureTextEx(menuFont(s), t, size, size * 0.06f); }

    void columnText(const Screen &s, const char *t, Vector2 at, float size, Color c)
    {
        const float off = std::max(1.0f, size * 0.03f);
        DrawTextEx(menuFont(s), t, Vector2{at.x + off, at.y + off}, size, size * 0.06f, Color{0, 0, 0, static_cast<unsigned char>(c.a * 0.7f)});
        DrawTextEx(menuFont(s), t, at, size, size * 0.06f, c);
    }

    Color blend(Color a, Color b, float t)
    {
        return Color{mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), mix(a.a, b.a, t)};
    }

    // The row of choice i (the mouse's box): from the window's edge to a little after the word.
    Rectangle columnRow(const Screen &s, int i, float h)
    {
        const float u = h / 100.0f;
        return Rectangle{0.0f, (46.0f + 8.2f * i) * u, kColX * u + columnMeasure(s, kItems[i], 6.6f * u).x + 8.0f * u, 8.2f * u};
    }

    const char *discWord(const Screen &s) { return s.disc.empty() ? "INSERT DISC" : "CHANGE DISC"; }

    // CHANGE DISC and, after it, INSTALL or VERIFY.
    Rectangle columnDisc(const Screen &s, bool install, float h)
    {
        const float u = h / 100.0f, size = 2.7f * u, y = 90.0f * u, room = 1.5f * u;
        const float first = columnMeasure(s, discWord(s), size).x + 2.0f * room;
        const float x = kColX * u;
        if (!install)
            return Rectangle{x, y, first, 5.0f * u};
        return Rectangle{x + first + 1.6f * u, y, columnMeasure(s, s.verify ? "VERIFY" : "INSTALL", size).x + 2.0f * room, 5.0f * u};
    }

    void columnButton(const Screen &s, const char *word, Rectangle b, float glow, float h)
    {
        const float u = h / 100.0f, size = 2.7f * u, g = std::clamp(glow, 0.0f, 1.0f);
        DrawRectangleRec(b, blend(Color{12, 7, 5, 150}, Color{150, 38, 20, 235}, g));
        DrawRectangleLinesEx(b, std::max(1.0f, 0.15f * u), blend(Color{160, 138, 94, 150}, Color{230, 200, 140, 255}, g));
        const Vector2 m = columnMeasure(s, word, size);
        columnText(s, word, Vector2{b.x + (b.width - m.x) * 0.5f, b.y + (b.height - m.y) * 0.5f}, size,
                   blend(Color{214, 202, 180, 255}, Color{255, 246, 228, 255}, g));
    }

    void drawColumn(const Screen &s, float w, float h)
    {
        const float u = h / 100.0f;
        ClearBackground(Color{12, 10, 8, 255});
        const Look &l = s.look;
        sorColumnPicture(s.hasBackground ? &s.background : nullptr, w, h, l.backgroundX, l.backgroundY, l.brighten, "START");
        const int ih = static_cast<int>(h + 1), x1 = static_cast<int>(52.0f * u), x2 = static_cast<int>(100.0f * u);
        DrawRectangleGradientH(0, 0, x1, ih, Color{8, 5, 4, 237}, Color{8, 5, 4, 199});
        DrawRectangleGradientH(x1, 0, x2 - x1, ih, Color{8, 5, 4, 199}, Color{8, 5, 4, 0});
        DrawRectangleGradientV(0, static_cast<int>(76.0f * u), static_cast<int>(w + 1), ih - static_cast<int>(76.0f * u), Color{8, 5, 4, 0}, Color{8, 5, 4, 191});

        if (s.hasLogo)
        {
            const float lh = 35.0f * u, lw = lh * s.logo.width / s.logo.height;
            DrawTexturePro(s.logo, Rectangle{0, 0, static_cast<float>(s.logo.width), static_cast<float>(s.logo.height)},
                           Rectangle{(kColX - 1.0f) * u, 6.0f * u, lw, lh}, Vector2{0, 0}, 0.0f, WHITE);
        }
        else
            columnText(s, "SHADOW OF ROME", Vector2{kColX * u, 20.0f * u}, 6.0f * u, Color{217, 178, 106, 255});

        for (int i = 0; i < kItemCount; ++i)
        {
            const float g = std::clamp(s.glow[i], 0.0f, 1.0f), size = (4.6f + 2.0f * g) * u;
            const Rectangle row = columnRow(s, i, h);
            const float cy = row.y + row.height * 0.5f, x = kColX * u;
            if (g > 0.004f)
                DrawPoly(Vector2{x + 1.1f * u, cy}, 4, 1.15f * u * g, 0.0f, Color{255, 154, 60, static_cast<unsigned char>(255 * g)});
            const Vector2 m = columnMeasure(s, kItems[i], size);
            const bool off = i == 0 && s.startOff(); // START, dark until a disc is in
            columnText(s, kItems[i], Vector2{x + 4.2f * u * g, cy - m.y * 0.5f}, size,
                       off ? Color{140, 130, 115, 110} : blend(Color{201, 189, 168, 255}, Color{244, 234, 219, 255}, g));
        }

        if (s.discButton)
        {
            const float size = 2.1f * u, cy = 86.6f * u, r = 1.35f * u;
            const Vector2 c{kColX * u + r, cy};
            const Color gold{217, 178, 106, 255};
            DrawRing(c, r * 0.84f, r, 0.0f, 360.0f, 48, gold);
            DrawRing(c, r * 0.22f, r * 0.38f, 0.0f, 360.0f, 32, gold);
            const char *name = s.disc.empty() ? "NO DISC INSERTED" : s.disc.c_str();
            const Vector2 m = measure(s, name, size, size * 0.08f);
            text(s, name, Vector2{c.x + r + 1.3f * u, cy - m.y * 0.5f}, size, size * 0.08f, Color{225, 214, 194, 255});
            columnButton(s, discWord(s), columnDisc(s, false, h), s.discGlow, h);
        }
        if (s.installOffered())
            columnButton(s, s.verify ? "VERIFY" : "INSTALL", columnDisc(s, true, h), s.installGlow, h);

        // Bottom right: what happened, for a few seconds (two lines when it is long), else the keys.
        const bool noted = GetTime() < s.noteUntil;
        const float size = (noted ? 2.5f : 2.0f) * u, right = w - kColX * u, room = std::max(10.0f * u, right - 62.0f * u);
        std::string a = noted ? s.note : "ENTER  SELECT", b = noted ? std::string() : std::string("VERSION ") + sorVersione();
        if (b.empty() && measure(s, a.c_str(), size, size * 0.06f).x > room)
        {
            size_t cut = a.rfind(' ', a.size() / 2 + 4);
            if (cut != std::string::npos)
            {
                b = a.substr(cut + 1);
                a.resize(cut);
            }
        }
        float widest = std::max(measure(s, a.c_str(), size, size * 0.06f).x, b.empty() ? 0.0f : measure(s, b.c_str(), size, size * 0.06f).x);
        const float fitted = widest > room ? size * room / widest : size;
        const Color c = noted ? Color{255, 243, 218, 255} : Color{214, 202, 180, 230};
        float y = 94.0f * u - (b.empty() ? 1.0f : 2.3f) * fitted;
        for (const std::string *t : {&a, &b})
            if (!t->empty())
            {
                text(s, t->c_str(), Vector2{right - measure(s, t->c_str(), fitted, fitted * 0.06f).x, y}, fitted, fitted * 0.06f, c);
                y += fitted * 1.3f;
            }
    }

    void draw(const Screen &s, float w, float h)
    {
        if (s.look.column)
        {
            drawColumn(s, w, h);
            return;
        }
        ClearBackground(Color{12, 10, 8, 255});
        sorMenuPicture(s.hasBackground ? &s.background : nullptr, w, h, s.look.backgroundX, s.look.backgroundY, "START");
        const float dark = std::clamp(s.look.darken, 0.0f, 100.0f) / 100.0f;
        if (dark > 0.0f)
            DrawRectangle(0, 0, static_cast<int>(w + 1), static_cast<int>(h + 1), Color{0, 0, 0, static_cast<unsigned char>(255 * dark)});

        // The chosen choice's bar, under the band so the band's edge line stays whole.
        for (int i = 0; i < kItemCount; ++i)
        {
            Vector2 q[4];
            const float g = std::clamp(s.glow[i], 0.0f, 1.0f);
            if (g < 0.004f || !hoverBar(s, i, w, h, q))
                continue;
            const float a = g * std::clamp(s.look.hoverOpacity, 0.0f, 100.0f) / 100.0f;
            const Color c{s.look.hoverColor.r, s.look.hoverColor.g, s.look.hoverColor.b, static_cast<unsigned char>(255 * a)};
            // The thin frame is the bar's border, away from the band and the bar's tip (hover_frame_gap), as thick as
            // hover_frame; the red fills only what is inside it. Without a frame the red fills the whole bar.
            const float gap = h * s.look.hoverFrameGap / 100.0f, thick = std::max(1.0f, h * s.look.hoverFrame / 100.0f);
            Vector2 o[4], n[4];
            const bool framed = s.look.hoverFrame > 0.0f && insetBar(q, gap, o) && insetBar(q, gap + thick, n);
            const Vector2 *fill = framed ? n : q;
            tri(fill[0], fill[1], fill[2], c);
            tri(fill[0], fill[2], fill[3], c);
            if (framed)
            {
                const Color fc{s.look.hoverFrameColor.r, s.look.hoverFrameColor.g, s.look.hoverFrameColor.b,
                               static_cast<unsigned char>(255 * g)};
                for (int e = 0; e < 4; ++e)
                {
                    const int f = (e + 1) % 4;
                    tri(o[e], o[f], n[f], fc);
                    tri(o[e], n[f], n[e], fc);
                }
            }
        }
        drawBand(s, w, h);
        drawCity(s, w, h);
        drawLogo(s, w, h);
        if (s.discButton)
            drawDisc(s, w, h, nullptr, true);
        if (s.installOffered())
            drawInstall(s, w, h, nullptr, true);

        if (!s.look.title.empty())
        {
            const float size = h * s.look.titleSize / 100.0f;
            const float spacing = size * s.look.titleSpacing / 100.0f;
            const Vector2 m = measure(s, s.look.title.c_str(), size, spacing);
            const Vector2 at{w * s.look.titleX / 100.0f - m.x * 0.5f, h * s.look.titleY / 100.0f - m.y * 0.5f};
            text(s, s.look.title.c_str(), at, size, spacing, Color{245, 238, 225, 255});
        }

        for (int i = 0; i < kItemCount; ++i)
        {
            const Rectangle b = itemBox(s, i, w, h);
            const float size = h * s.look.menuSize / 100.0f;
            const bool on = i == s.selected;
            const bool off = i == 0 && s.startOff(); // START, dark until a disc is in
            text(s, kItems[i], Vector2{b.x, b.y}, size, size * 0.12f,
                 off ? Color{120, 112, 100, 90} : on ? Color{255, 250, 240, 255} : Color{200, 190, 175, 170});
            if (on && s.look.underline) // a thin line under the chosen word (underline = 1)
            {
                const float lineH = std::max(2.0f, size * 0.05f);
                DrawRectangleRec(Rectangle{b.x, b.y + b.height * 0.98f, b.width, lineH}, Color{230, 200, 140, 230});
            }
        }

        if (GetTime() < s.noteUntil)
        {
            float size = h * 0.028f;
            Vector2 m = measure(s, s.note, size, size * 0.1f);
            if (m.x > w * 0.94f) {
                size *= w * 0.94f / m.x;
                m = measure(s, s.note, size, size * 0.1f);
            }
            const float cx = std::clamp(w * s.look.menuX / 100.0f, m.x * 0.5f, std::max(m.x * 0.5f, w - m.x * 0.5f));
            text(s, s.note, Vector2{cx - m.x * 0.5f, h * 0.95f - m.y * 0.5f}, size, size * 0.1f, Color{230, 220, 200, 230});
        }
    }

    void unload(Screen &s)
    {
        sorSettingsUnload();
        if (sideShader.id) UnloadShader(sideShader);
        sideShader = {}; sideUniform = -1; sideTried = false;
        if (s.hasBackground)
            UnloadTexture(s.background);
        if (s.hasLogo)
            UnloadTexture(s.logo);
        if (s.hasFont)
            UnloadFont(s.font);
        if (s.hasMenuFont)
            UnloadFont(s.menuFont);
        s.hasBackground = s.hasLogo = s.hasFont = s.hasMenuFont = false;
    }

    // What the SETTINGS page borrows from the menu: letters, picture, gold, the band's slant and the bar.
    SorSettingsStyle settingsStyle(const Screen &s, float w, float h)
    {
        const Look &l = s.look;
        SorSettingsStyle st;
        st.font = s.hasFont ? &s.font : nullptr;
        st.column = l.column;
        st.brighten = l.brighten;
        st.titleFont = l.column && s.hasMenuFont ? &s.menuFont : st.font;
        st.picture = s.hasBackground ? &s.background : nullptr;
        st.pictureX = l.backgroundX;
        st.pictureY = l.backgroundY;
        st.line = l.bandLineColor;
        st.lean = h > 0.0f ? w * (l.bandRightBottom - l.bandRightTop) / (100.0f * h) : 0.0f;
        st.bar = l.hoverColor;
        st.barOpacity = l.hoverOpacity;
        st.barFrame = l.hoverFrame;
        st.barFrameGap = l.hoverFrameGap;
        st.barFrameColor = l.hoverFrameColor;
        return st;
    }

    bool photo(Screen &s, const char *file)
    {
        int w = 2560, h = 1080;
        if (const char *size = std::getenv("SOR_START_SCREEN_SIZE"))
            std::sscanf(size, "%dx%d", &w, &h);
        w = std::clamp(w, 64, 8192);
        h = std::clamp(h, 64, 8192);
        RenderTexture2D rt = LoadRenderTexture(w, h);
        BeginTextureMode(rt);
        const char *page = std::getenv("SOR_START_SCREEN_PAGE"); // settings: the SETTINGS page instead of the menu
        if (page && (std::strcmp(page, "settings") == 0 || std::strcmp(page, "mods") == 0)) // mods: the MODS page
        {
            sorSettingsReadLook(inGameFolder(kIniName).c_str());
            if (std::strcmp(page, "mods") == 0)
                sorSettingsOpenMods();
            else
                sorSettingsOpen();
            const char *row = std::getenv("SOR_START_SCREEN_ROW");
            sorSettingsSelect(row ? std::atoi(row) : 0);
            sorSettingsDraw(settingsStyle(s, static_cast<float>(w), static_cast<float>(h)), static_cast<float>(w),
                            static_cast<float>(h));
        }
        else
            draw(s, static_cast<float>(w), static_cast<float>(h));
        EndTextureMode();
        Image img = LoadImageFromTexture(rt.texture);
        ImageFlipVertical(&img);
        const bool ok = ExportImage(img, file);
        UnloadImage(img);
        UnloadRenderTexture(rt);
        std::printf("[sor] start screen: photo %dx%d %s %s\n", w, h, ok ? "written to" : "NOT written to", file);
        std::fflush(stdout);
        return ok;
    }
}

// A test's photo of the page as it is now ("scatto"): SOR_MENU_SHOTS=<folder>, menu-01.png, menu-02.png...
static void photoNow(Screen &s, bool settingsOpen)
{
    static int number = 0;
    const char *folder = std::getenv("SOR_MENU_SHOTS");
    if (!folder || !*folder)
        return;
    int w = 1920, h = 1080;
    if (const char *size = std::getenv("SOR_START_SCREEN_SIZE"))
        std::sscanf(size, "%dx%d", &w, &h);
    w = std::clamp(w, 64, 8192);
    h = std::clamp(h, 64, 8192);
    RenderTexture2D rt = LoadRenderTexture(w, h);
    BeginTextureMode(rt);
    const float fw = static_cast<float>(w), fh = static_cast<float>(h);
    if (settingsOpen)
        sorSettingsDraw(settingsStyle(s, fw, fh), fw, fh);
    else
        draw(s, fw, fh);
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    char name[32];
    std::snprintf(name, sizeof name, "/menu-%02d.png", ++number);
    const bool ok = ExportImage(img, (std::string(folder) + name).c_str());
    UnloadImage(img);
    UnloadRenderTexture(rt);
    std::printf("[sor] start screen: photo %d %s\n", number, ok ? "written" : "NOT written");
    std::fflush(stdout);
}

// The switch, read before the window opens (main_sor.cpp decides from it when the black box starts).
bool sorSchermataInizialeAccesa()
{
    if (const char *photoFile = std::getenv("SOR_START_SCREEN_PHOTO"); photoFile && *photoFile)
        return true;
    if (const char *e = std::getenv("SOR_START_SCREEN"); e && *e)
        return e[0] == '1';
    g_dir = GetApplicationDirectory();
    return FileExists(inGameFolder("start-screen.on").c_str());
}

// Shows the start screen until START is chosen (true), or EXIT or the window is closed (false).
bool sorSchermataIniziale()
{
    g_dir = GetApplicationDirectory();
    Screen s;
    const char *photoFile = std::getenv("SOR_START_SCREEN_PHOTO");
    if (IsWindowState(FLAG_WINDOW_HIDDEN) && !(photoFile && *photoFile) && !sorMenuProva())
    {
        std::printf("[sor] start screen: skipped (hidden window)\n");
        std::fflush(stdout);
        if (sorDiscoEDiretto())
        {   // a test of the disc choice (SOR_FINESTRA=0, SOR_DISC_TEST_ISO): as START would; with
            // SOR_INSTALL_TEST_FOLDER, INSTALL first (the European disc copied there, no windows)
            std::string m;
            if (const char *t = std::getenv("SOR_INSTALL_TEST_FOLDER"); t && *t && sorDiscoInstalla(m) < 0)
                return false;
            const int r = sorDiscoScegli(m);
            if (r < 0)
                return false;
            sorSettingsStart();
            if (r == 1)
            {
                sorDiscoPassa(m);
                return false;
            }
            return true;
        }
        if (const char *t = std::getenv("SOR_SETTINGS_TEST"); t && *t)
            sorSettingsStart(); // a test of SETTINGS: the test file's choices, as at START
        return true;
    }
    checkIni(s, true);
    s.discButton = sorDiscoEDiretto() || (photoFile && *photoFile);
    s.disc = s.discButton ? sorDiscoInserito() : std::string();
    s.verify = s.discButton && sorDiscoVerificabile();
    if (const char *d = std::getenv("SOR_START_SCREEN_DISC"); photoFile && *photoFile && d)
    {
        s.disc = std::strcmp(d, "none") == 0 ? "" : d;
        s.verify = s.disc.ends_with(" - INSTALLED") || s.disc.ends_with(" - CHECK FILES");
    }
    if (s.startOff())
    {
        s.selected = kDiscItem;
        s.glow[0] = 0.0f;
        s.discGlow = 1.0f;
    }
    std::printf("[sor] start screen: disc %s\n", s.discButton ? (s.disc.empty() ? "none inserted (START dark)" : s.disc.c_str()) : "from the launcher");
    if (photoFile && *photoFile)
    {
        const bool ok = photo(s, photoFile);
        unload(s);
        std::fflush(stdout);
        std::_Exit(ok ? 0 : 4);
    }
    sorMenuProvaAperto(true);
    std::printf("[sor] start screen: shown\n");
    std::fflush(stdout);
    Vector2 lastMouse = GetMousePosition();
    bool stickHeld = false;
    int chosen = -1;
    bool settingsOpen = false;    // the SETTINGS page is on the screen
    double settingsLookAt = 0.0; // when its settings_ keys are read again
    while (chosen < 0)
    {
        if (sorMenuProva())
        {
            WaitTime(0.016); // a hidden window has no screen to wait for
            if (sorMenuProvaGiro())
                photoNow(s, settingsOpen);
        }
        if (WindowShouldClose())
        {
            std::printf("[sor] start screen: window closed\n");
            std::fflush(stdout);
            unload(s);
            return false;
        }
        checkIni(s, false);
        const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
        const bool alt = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);

        // The SETTINGS page, while it is open (sor_settings.cpp): it takes the keys and the window.
        if (settingsOpen)
        {
            if (GetTime() >= settingsLookAt)
            {
                sorSettingsReadLook(inGameFolder(kIniName).c_str());
                settingsLookAt = GetTime() + 0.5;
            }
            const SorSettingsStyle st = settingsStyle(s, w, h);
            const char *back = nullptr;
            if (!sorSettingsInput(st, w, h, &back))
            {
                settingsOpen = false;
                if (back)
                {
                    s.note = back;
                    s.noteUntil = GetTime() + 3.0;
                }
                lastMouse = GetMousePosition();
            }
            if (menuKeyPressed(KEY_F11) || (alt && menuKeyPressed(KEY_ENTER)))
                sorSchermoIntero(GetWindowHandle());
            BeginDrawing();
            if (settingsOpen)
                sorSettingsDraw(st, w, h);
            else
                draw(s, w, h);
            EndDrawing();
            continue;
        }

        // Choose.
        int move = 0;
        if (menuKeyPressed(KEY_UP) || menuKeyPressed(KEY_W) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_UP))
            move = -1;
        if (menuKeyPressed(KEY_DOWN) || menuKeyPressed(KEY_S) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN))
            move = 1;
        const float stick = IsGamepadAvailable(0) ? GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) : 0.0f;
        if (std::abs(stick) > 0.6f)
        {
            if (!stickHeld)
                move = stick < 0.0f ? -1 : 1;
            stickHeld = true;
        }
        else if (std::abs(stick) < 0.3f)
            stickHeld = false;
        const bool left = menuKeyPressed(KEY_LEFT) || menuKeyPressed(KEY_A) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT);
        const bool right = menuKeyPressed(KEY_RIGHT) || menuKeyPressed(KEY_D) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
        if (s.look.column)
        {
            if (move)
            {   // one list: the four choices, then the disc's row
                const int rows = kItemCount + (s.discButton ? 1 : 0);
                int at = std::min(s.selected, kItemCount);
                do
                    at = (at + move + rows) % rows;
                while (at == 0 && s.startOff());
                s.selected = at;
            }
            if (s.selected == kDiscItem && right && s.installOffered())
                s.selected = kInstallItem;
            else if (s.selected == kInstallItem && left)
                s.selected = kDiscItem;
        }
        else if (move)
        {
            if (s.selected == kDiscItem && move > 0 && s.installOffered()) // from the disc button down to INSTALL
                s.selected = kInstallItem;
            else if (s.selected == kInstallItem && move < 0) // and back up
                s.selected = kDiscItem;
            else if (s.selected == kDiscItem || s.selected == kInstallItem) // from the disc buttons into the menu
                s.selected = s.startOff() ? 1 : 0;
            else
            {
                s.selected = (s.selected + move + kItemCount) % kItemCount;
                if (s.selected == 0 && s.startOff())
                    s.selected = (s.selected + move + kItemCount) % kItemCount;
            }
        }
        // left and right: between the disc button and the menu
        if (!s.look.column && s.discButton && left)
            s.selected = kDiscItem;
        else if (!s.look.column && (s.selected == kDiscItem || s.selected == kInstallItem) && right)
            s.selected = s.startOff() ? 1 : 0;

        const Vector2 mouse = GetMousePosition();
        const bool mouseMoved = mouse.x != lastMouse.x || mouse.y != lastMouse.y;
        lastMouse = mouse;
        int under = -1;
        for (int i = 0; i < kItemCount; ++i)
        {
            if (s.look.column)
            {
                if (CheckCollisionPointRec(mouse, columnRow(s, i, h)))
                    under = i;
                continue;
            }
            Vector2 q[4];
            if (hoverBar(s, i, w, h, q)) // the whole bar is the choice's button
            {
                if (insideBar(q, mouse))
                    under = i;
                continue;
            }
            Rectangle b = itemBox(s, i, w, h);
            b.x -= b.height * 0.3f; // a little room around the word
            b.width += b.height * 0.6f;
            if (CheckCollisionPointRec(mouse, b))
                under = i;
        }
        if (s.discButton)
        {
            Rectangle discBox{};
            if (s.look.column)
                discBox = columnDisc(s, false, h);
            else
                drawDisc(s, w, h, &discBox, false);
            if (CheckCollisionPointRec(mouse, discBox))
                under = kDiscItem;
        }
        if (s.installOffered())
        {
            Rectangle installBox{};
            if (s.look.column)
                installBox = columnDisc(s, true, h);
            else
                drawInstall(s, w, h, &installBox, false);
            if (CheckCollisionPointRec(mouse, installBox))
                under = kInstallItem;
        }
        const bool offStartClicked = under == 0 && s.startOff() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (under == 0 && s.startOff())
            under = -1; // dark START: not chosen by the mouse
        if (under >= 0 && mouseMoved)
            s.selected = under;

        // Confirm.
        int pick = -1;
        if ((menuKeyPressed(KEY_ENTER) && !alt) || menuKeyPressed(KEY_KP_ENTER) || menuKeyPressed(KEY_SPACE) ||
            IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT))
            pick = s.selected;
        if (under >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            pick = under;
        if (offStartClicked)
            pick = 0;
        if (pick == kDiscItem)
        {   // INSERT DISC / CHANGE DISC: the window to choose the image, then its files read (sor_disco.cpp)
            static std::string insertNote;
            const bool hadDisc = !s.disc.empty();
            const int r = sorDiscoInserisci(insertNote);
            s.disc = sorDiscoInserito();
            s.verify = sorDiscoVerificabile();
            if (r >= 0)
            {
                s.selected = 0;
                s.note = "DISC READ - PRESS START";
                s.noteUntil = GetTime() + 4.0;
            }
            else if (!(hadDisc && insertNote == "THE GAME NEEDS YOUR OWN COPY OF THE DISC")) // cancelled: the old disc stays
            {
                s.note = insertNote.c_str();
                s.noteUntil = GetTime() + 6.0;
            }
            std::printf("[sor] start screen: INSERT DISC -> %s\n", s.disc.empty() ? "no disc" : s.disc.c_str());
            std::fflush(stdout);
            lastMouse = GetMousePosition();
        }
        else if (pick == kInstallItem && s.installOffered())
        {   // INSTALL: the European disc copied into a folder the player chooses (sor_disco.cpp); START then plays from it
            static std::string installNote;
            const bool verifying = s.verify;
            const int r = verifying ? sorDiscoVerifica(installNote) : sorDiscoInstalla(installNote);
            s.disc = sorDiscoInserito();
            s.verify = sorDiscoVerificabile();
            if (r >= 0)
            {
                s.selected = 0;
                s.note = verifying ? installNote.c_str() : "INSTALLED - PRESS START (THE DISC IMAGE IS NO LONGER NEEDED)";
                s.noteUntil = GetTime() + 6.0;
            }
            else
            {
                s.note = installNote.c_str();
                s.noteUntil = GetTime() + 6.0;
            }
            std::printf("[sor] start screen: %s -> %s\n", verifying ? "VERIFY" : "INSTALL", !verifying && r >= 0 ? s.disc.c_str() : installNote.c_str());
            std::fflush(stdout);
            lastMouse = GetMousePosition();
        }
        else if (pick == 0 && s.startOff())
        {
            s.note = "INSERT THE DISC FIRST: PRESS INSERT DISC";
            s.noteUntil = GetTime() + 4.0;
            s.selected = kDiscItem;
        }
        else if (pick == 0 && sorDiscoEDiretto())
        {   // started by itself: the disc first (sor_disco.cpp), and its messages on this screen
            static std::string discNote;
            const int r = sorDiscoScegli(discNote);
            if (r < 0)
            {
                s.note = discNote.c_str();
                s.noteUntil = GetTime() + 12.0;
                s.disc = sorDiscoInserito();
                s.verify = sorDiscoVerificabile();
                if (discNote.find("CHANGE DISC") != std::string::npos) s.selected = kDiscItem;
            }
            else if (r == 1)
            {
                sorSettingsStart();
                if (sorDiscoPassa(discNote))
                {
                    unload(s);
                    return false;
                }
                s.note = discNote.c_str();
                s.noteUntil = GetTime() + 6.0;
            }
            else
                chosen = 0;
        }
        else if (pick == 0)
            chosen = 0;
        else if (pick == 1)
        {
            sorSettingsReadLook(inGameFolder(kIniName).c_str());
            settingsLookAt = GetTime() + 0.5;
            sorSettingsOpen();
            settingsOpen = true;
            s.noteUntil = 0.0;
            std::printf("[sor] start screen: SETTINGS\n");
            std::fflush(stdout);
        }
        else if (pick == 2)
        {
            sorSettingsReadLook(inGameFolder(kIniName).c_str());
            settingsLookAt = GetTime() + 0.5;
            sorSettingsOpenMods(); // the settings page with only MODS (sor_settings.cpp, sor_mods.cpp)
            settingsOpen = true;
            s.noteUntil = 0.0;
            std::printf("[sor] start screen: MODS\n");
            std::fflush(stdout);
        }
        else if (pick == 3)
        {
            std::printf("[sor] start screen: EXIT\n");
            std::fflush(stdout);
            unload(s);
            return false;
        }

        // The bars fade in and out in about a tenth of a second.
        const float dt = std::min(GetFrameTime(), 0.1f);
        for (int i = 0; i < kItemCount; ++i)
            s.glow[i] += ((i == s.selected ? 1.0f : 0.0f) - s.glow[i]) * std::min(1.0f, dt * 14.0f);
        s.discGlow += ((s.selected == kDiscItem || under == kDiscItem ? 1.0f : 0.0f) - s.discGlow) * std::min(1.0f, dt * 14.0f);
        s.installGlow += ((s.selected == kInstallItem || under == kInstallItem ? 1.0f : 0.0f) - s.installGlow) * std::min(1.0f, dt * 14.0f);

        if (menuKeyPressed(KEY_F11) || (alt && menuKeyPressed(KEY_ENTER)))
            sorSchermoIntero(GetWindowHandle());

        BeginDrawing();
        draw(s, w, h);
        EndDrawing();
    }
    sorMenuProvaAperto(false);
    std::printf("[sor] start screen: START\n");
    std::fflush(stdout);
    sorSettingsStart(); // the choices saved in SETTINGS (launcher.ini) into the game's environment
    unload(s);
    return true;
}
