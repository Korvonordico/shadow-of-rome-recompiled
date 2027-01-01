// The SETTINGS page of the start screen (sor_settings.cpp) and what the start screen (sor_inizio.cpp) lends it.
#pragma once

#include "raylib.h"

void sorMenuPicture(const Texture2D *picture, float w, float h, float focusX, float focusY, const char *page);
void sorColumnPicture(const Texture2D *picture, float w, float h, float focusX, float focusY, float brighten, const char *page);

// The start screen's look, lent to the page each frame: its letters, its picture, the band's gold line and slant,
// and the menu's bar behind the chosen choice (the page marks its chosen row the same way).
struct SorSettingsStyle
{
    const Font *font = nullptr;          // the menu's letters (nullptr: raylib's own)
    const Font *titleFont = nullptr;     // the titles' letters (nullptr: raylib's own)
    bool column = false;                 // style = column: the start screen's new look on this page too
    float brighten = 0.0f;               // the picture made brighter, in percent (column)
    const Texture2D *picture = nullptr;  // the menu's picture (nullptr: none)
    float pictureX = 50.0f, pictureY = 50.0f; // which part of it stays in view (background_x / background_y)
    Color line{150, 120, 70, 255};       // the band's line (gold)
    float lean = 0.0f;                   // the band's slant: pixels across per pixel down
    Color bar{24, 10, 8, 255};           // hover_color
    float barOpacity = 75.0f;            // hover_opacity
    float barFrame = 0.2f, barFrameGap = 0.8f; // hover_frame, hover_frame_gap
    Color barFrameColor{150, 120, 70, 255};    // hover_frame_color
};

// start-screen.ini read again (sor_inizio.cpp): the page's own keys (settings_...), added to the file when missing.
void sorSettingsReadLook(const char *iniPath);
// SETTINGS chosen in the menu: launcher.ini read.
void sorSettingsOpen();
void sorSettingsOpenMods(); // the same page with only the MODS section, under the title MODS (the menu's MODS)
// One frame of the page's keys and mouse. False: back to the menu; *note is then what the menu shows for a moment
// (nullptr: nothing).
bool sorSettingsInput(const SorSettingsStyle &style, float w, float h, const char **note);
// The page drawn (between BeginDrawing and EndDrawing, or into a photo).
void sorSettingsDraw(const SorSettingsStyle &style, float w, float h);
// Photos: the chosen row.
void sorSettingsSelect(int row);
// START: the saved choices into the game's environment, and SCREEN into the window's shape.
void sorSettingsStart();
// The pictures of the pages, released with the menu's own.
void sorSettingsUnload();
void sorSettingsEarly();
