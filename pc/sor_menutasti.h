// The start screen's keys: raylib's own, plus in a test (SOR_MENU_TEST=1 with SOR_TELECOMANDO, hidden window) the ones the
// remote sends, one for each picture (pc/sor_prove.cpp). In a normal game only raylib's.
#pragma once
#include <raylib.h>
bool sorMenuProva();              // the test is on: the start screen works in the hidden window too
void sorMenuProvaAperto(bool on); // from here to START the remote's keys go to the menu
bool sorMenuProvaGiro();          // next command: true for a photo instead of a key
bool sorMenuProvaTasto(int key);  // this picture's key is this one
int sorMenuProvaPrendi();         // this picture's key, taken (0 = none)
inline bool menuKeyPressed(int key) { return IsKeyPressed(key) || sorMenuProvaTasto(key); }
inline int menuGetKeyPressed()
{
    const int k = sorMenuProvaPrendi();
    return k ? k : GetKeyPressed();
}
