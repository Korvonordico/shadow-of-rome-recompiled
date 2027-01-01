# Every test in full

The short list is in the [README](../README.md#what-was-tested). ✅ done, 🟡 only in part or with problems, ⬜ not yet.

## The first weeks, day by day

| What | By me | By the AIs |
|---|:---:|:---:|
| <b>31 October 2026, before the speed work</b>: From the desktop shortcut: menu, New Game, into the first arena. <i>Works, but extremely slow</i> | 🟡 |  |
| <b>31 October 2026, after the speed work</b>: About three minutes in the first arena with a PS4 controller: walking and fighting (<a href="docs/first-arena-by-hand.mp4">one minute of it, MP4</a>, 9 MB, no sound, recorded before the camera fix and with the processor drawing). <i>Works</i> | ✅ |  |
| <b>2 November 2026, with patch <code>0016</code></b>: From my own save, past the "City Arena" title card, watched the movie and played on. <i>Works. Seen, not fixed then: glitches on the floor, and the speed is not steady (short slowdowns)</i> | 🟡 |  |
| <b>0.0.7</b>: The game started from the ready-made package. <i>Works</i> | ✅ |  |
| <b>6 November 2026, the video card at 3x, from the launcher</b>: Played on through the Germanian Forest up to Octavianus in front of the procession. <i>Works, no freeze</i> | ✅ |  |
| <b>6 November 2026, the shadows fix</b>: The room where long dark stripes joined the characters. <i>Fixed: the shadows look right</i> | ✅ |  |
| <b>6 November 2026, 1.9</b>: 60 frames per second with VSYNC on DirectX 12 (180 Hz screen), SHARPNESS low and high, full screen. <i>Works: smooth, sharp</i> | ✅ |  |
| <b>6 November 2026, 1.9 in 16:9</b>: Played with movies and talks, before and after the sound fix. <i>Works: the voices are now in time with the lips. The talks were shown 4:3: changed after this test, so that they stay wide</i> | ✅ |  |
| <b>9 November 2026, 2.5</b>: Long movies at 60 frames per second to the end (180 Hz screen), Start on story movies; changing keys, buttons and mouse buttons; the mouse camera and the free camera; every DEBUG option; VIGNETTE off; menus and movies in 16:9 and 21:9; BGM and SE VOLUME; Alt+Tab. <i>Works</i> | ✅ |  |
| <b>10 November 2026, 2.5</b>: TOGGLE; the final package unpacked into an empty folder; Chapter 1 up to the Germanian Forest. <i>Works. In the Germanian Forest the water shows a blurred, slightly magnified copy of the screen instead of the forest's reflection (fixed in 2.9.3)</i> | 🟡 |  |
| <b>10 November 2026, 2.6</b>: PCSX2's VU1, 60 frames per second on a FreeSync screen, FIELD OF VIEW +30%, SMOOTH AUDIO, UPSCALE FIX "special", the mouse while crouching, the final package unpacked into an empty folder; Chapter 1 to the end, with the DEBUG cheats and the highest settings: DirectX 12 at 8x, 21:9, sharpness high, FXAA, VSYNC, FIELD OF VIEW +30%. <i>Works; the water in the Germanian Forest is still wrong (fixed in 2.9.3)</i> | 🟡 |  |

## How each part was first reached

| What | By me | By the AIs |
|---|:---:|:---:|
| Start: language, video mode, memory card, warnings, CAPCOM logo, opening movie, title screen | ✅ | ✅ |
| Every menu: New Game, Load Game, Secrets of Rome, Options |  | ✅ |
| The first arena (the First Match), at full speed. A script played it to its end, with help (see below) | ✅ | ✅ |
| Saving and loading. A script saved after the First Match and after City Arena Round I (that win was forced), closed the game and loaded both | ✅ | ✅ |
| The movies after the first arena, and the "City Arena" title card | ✅ |  |
| Chapter 1: the Roman camp in a forest | ✅ | ✅ |
| The Forum in Rome (Octavianus), then a street | ✅ | ✅ |
| The Germanian Forest (Agrippa). In a scripted test it froze once, after about 95 minutes; two later runs, of 46 and 108 minutes, did not, and it never froze by hand | ✅ | ✅ |
| The fort: its key, the inside (053), the wall (054) and the two areas after it (055, 056). On the wall a script could not open the big door: two archers were left that it could not reach | ✅ | ✅ |
| City Arena Rounds II and III, the first Octavianus stage (by script, with each win forced) | ✅ | ✅ |
| On to Octavianus in front of the procession | ✅ |  |
| The rest of the story, to the end credits. By script: 30 of 31 later stages loaded and ran, each reached by a forced ending | ✅ | ✅ |

## The four chapters, up to 2.9.4

| What | By me | By the AIs |
|---|:---:|:---:|
| <b>1. The Wickedness of Men</b>: Played by hand to the end in 2.6 (in 2.5 up to the Germanian Forest), played again by hand in 2.9.3 with the water fixed, no problems seen | ✅ |  |
| <b>2. Baptism by Fire</b>: Played by hand to the end in 2.9.3, no problems seen | ✅ |  |
| <b>3. Wrath of the Gods</b>: Played by hand to the end with the 2.9.4 test build (European disc) | ✅ |  |
| <b>4. Restoration to Glory</b>: Played by hand to the end credits with the 2.9.4 test build (European disc) | ✅ |  |

## Version 2.5

| What | By me | By the AIs |
|---|:---:|:---:|
| Changing keys and controller buttons, Delete and Backspace, swapping two keys | ✅ |  |
| Mouse buttons and the wheel as keys | ✅ |  |
| TOGGLE: one press holds a button, the next lets it go | ✅ |  |
| The mouse turning the camera (MOUSE LOOK, SPEED, Y), Alt frees the pointer | ✅ |  |
| Alt+Tab: the picture comes back by itself | ✅ |  |
| Movies in time with their sound at 60 frames per second (long movie, 180 Hz screen) | ✅ |  |
| Start skips every movie | ✅ |  |
| 16:9 and 21:9: menus and scenes stretched, only the movies 4:3 | ✅ |  |
| VIGNETTE off | ✅ |  |
| ANTIALIASING (FXAA) | ✅ |  |
| RESOLUTION 6x and 8x | ✅ |  |
| BGM VOLUME and SE VOLUME | ✅ |  |
| UPDATES, error messages, the new look and icon | ✅ |  |
| DEBUG: invincible, weapons, one hit, money, unlock all, no films | ✅ |  |
| DEBUG: free camera (F8), wireframe (F7), engine panel (F12) | ✅ |  |
| The test package, unpacked into an empty folder | ✅ |  |
| First-time settings (no <code>launcher.ini</code>) |  | ✅ |
| The log in <code>logs</code> | ✅ |  |
| The final 2.5 package, unpacked into an empty folder | ✅ |  |
| Chapter 1 up to the Germanian Forest (the whole game: see <a href="../README.md#what-was-tested">The chapters</a>) | ✅ |  |

## Version 2.6

| What | By me | By the AIs |
|---|:---:|:---:|
| PCSX2's VU1 against the old one, program by program (389,737 programs, no difference) |  | ✅ |
| 60 frames per second with VSYNC, DirectX 12 at 8x, FreeSync screen (180 Hz): 98 to 99% of the pictures on time, read from the log | ✅ |  |
| The effects made at the start: none made in the middle of play | ✅ |  |
| FIELD OF VIEW at +30% | ✅ |  |
| SMOOTH AUDIO, and the sound in the pause menu | ✅ |  |
| Running in a diagonal with a controller (better; my own controller is not reliable) | ✅ |  |
| Crouching (L2): the mouse turns the view in every direction | ✅ |  |
| UPSCALE FIX "special" at 4x and 8x: no double outline on the characters and on far trees | ✅ |  |
| Chapter 1 to the end, with the DEBUG cheats and the highest settings (the whole game: see <a href="../README.md#what-was-tested">The chapters</a>) | ✅ |  |
| The final 2.6 package, unpacked into an empty folder | ✅ |  |

## Version 2.7

| What | By me | By the AIs |
|---|:---:|:---:|
| ReShade on with DirectX 12: F1 opens its menu, the effects change the picture, the game stays smooth, a preset saved and loaded | ✅ |  |
| The smaller writing in the launcher's pages | ✅ |  |

## Version 2.8

| What | By me | By the AIs |
|---|:---:|:---:|
| The launcher reads the Russian disc, the European disc, and refuses another game |  | ✅ |
| The Russian disc: the game in Russian, played for a while | ✅ |  |

## Version 2.9 to 2.9.2

| What | By me | By the AIs |
|---|:---:|:---:|
| 2.9.2: the published package unpacked into an empty folder: the launcher says 2.9.2; DirectX 12 with RESHADE off, F1 does nothing; RESHADE on, F1 opens ReShade's menu and F2 turns its effects off and on | ✅ |  |
| 2.9.2: Vulkan with RESHADE off and on, in the author's own game folder (same launcher as the package): the game starts; ReShade does not appear, as expected with Vulkan | ✅ |  |
| 2.9.2: Vulkan with a ReShade installed for Vulkan games (added by hand as ReShade's setup does): RESHADE off, ReShade does not start (with 2.9.1 it did); on, it starts |  | ✅ |
| 2.9.1: FULL SCREEN saved in OPTIONS, the game starts in full screen (Russian disc, Vulkan) |  | ✅ |
| The 2.9 package unpacked into an empty folder, European disc: the game starts, OSD off the first time |  | ✅ |
| The same package with the Russian disc: the game starts in Russian |  | ✅ |
| RESHADE on changes the picture, off leaves it as the game draws it, no <code>dxgi.dll</code> made |  | ✅ |
| F1 and F2 for ReShade: F2 turns the effects off and on | ✅ |  |
| The black box: 25 real pictures with DirectX 12, DirectX 11 and Vulkan |  | ✅ |
| Texture packs on the menus: sizes and transparency | ✅ |  |
| A film replaced by an MP4 | ✅ |  |
| G-SYNC on a 180 Hz screen (RTX 3070 Ti, 2.9.1, full screen): variable refresh on, each picture shown about 1 ms after the game makes it; lost when another program came in front (the log says which) and back on when the game came in front again |  | ✅ |

## Version 2.9.3

| What | By me | By the AIs |
|---|:---:|:---:|
| Chapters 1 and 2 to the end, no problems seen | ✅ |  |
| The water in the Germanian Forest, now as on the PS2 | ✅ | ✅ |
| The American disc: the first arena and its fights, the mouse, the DEBUG page and its cheats, the free camera | ✅ | ✅ |
| UPSCALE FIX on SPECIAL + NATIVE: no double outline far away, the torches' glow in its place | ✅ |  |
| Sharper water with UPSCALE FIX on | ✅ |  |
| The OSD stays sharp with ReShade on | ✅ |  |

## Version 2.9.4

| What | By me | By the AIs |
|---|:---:|:---:|
| The whole game, all four chapters, to the end credits (European disc) | ✅ |  |
| Every area of the story, visited by a test script |  | ✅ |
| Hours of play, saving and loading in a row and fast key presses, in hidden test copies: about 5.7 hours, no crash, 95 saves and 97 loads, none wrong |  | ✅ |
| F11, Alt+Tab and resizing the window during films and menus | ✅ |  |

## Version 2.9.5

| What | By me | By the AIs |
|---|:---:|:---:|
| POST EFFECTS on CLEAN in the forest and on the river of Chapter 1: the water and the dim fog stay | ✅ | ✅ |
| A fade between two scenes, with CLEAN | ✅ |  |
| The HD opening movie with the American disc | ✅ | ✅ |
| CONTROLS > KEYBOARD: RESET gives the starting keys (American disc) | ✅ |  |
| The Russian version with this version's changes | ✅ |  |
| CONTROLS > CONTROLLER with a PS4 controller: seven buttons changed, saved, and used by the game | ✅ |  |
| The picture comes back after minimizing, with DirectX 12 | ✅ | ✅ |
| The picture comes back after minimizing, with DirectX 11 and Vulkan |  | ✅ |
| The first start in an empty folder: the launcher writes the starting settings |  | ✅ |
| DirectX 11, about 5 minutes with RESHADE on and 5 off: smooth, no problems | ✅ |  |
| A screen without G-SYNC (turned off in the NVIDIA panel): smooth, no problems | ✅ |  |
| 50 frames per second with the video card, chosen in the game's Change video mode (and back to 60) | ✅ |  |
| FRAME RATE 50 in the launcher: the game stays at 60 when it has saved 60 (see <a href="../README.md#known-problems">What does not work yet</a>) | 🟡 |  |

## American disc, up to 2.9.5

| What | By me | By the AIs |
|---|:---:|:---:|
| Start to the first arena (memory card created, warning, Capcom logo, opening movie, title, New Game, arena movie, "First Match") | ✅ | ✅ |
| Fighting in the first arena | ✅ |  |
| Widescreen 16:9 and 21:9 (video card, 2x, DirectX 11), HUD in place |  | ✅ |
| 60 FPS and frame pacing: steady 60, no late frames in the report (180 Hz screen) |  | ✅ |
| Sound: made in real time (about 98%), as in the European game; listened to by hand: fine | ✅ | ✅ |
| Field of view and vignette off |  | ✅ |
| Free camera (F8) | ✅ | ✅ |
| Cheats and the DEBUG page | ✅ |  |
| Mouse look | ✅ |  |
| Launcher picking the program from the disc | ✅ |  |
| HD opening movie (2.9.5): the game finds it in the European disc's folder and plays it to the end (5411 pictures, as the European game) | ✅ | ✅ |
| Texture packs: the HD title picture and TrippyPit's pack load, sharper than without | ✅ | ✅ |

## Version 2.9.6

| What | By me | By the AIs |
|---|:---:|:---:|
| <b>The whole game</b>, European disc, in Italian, to the end credits | ✅ | 🟡 |
| <b>The whole game</b>, American disc, to the end credits | ✅ | 🟡 |
| Wide screen: the life bar, the weapons and the crowd's gauge keep their shape | ✅ | ✅ |
| Wide screen: explanations, talks, NOW LOADING, story and chapter pages | ✅ | ✅ |
| Wide screen: map of Rome, end-of-level question, Game Over, mini games | ⬜ | ✅ |
| The new lock-on dot and the lines on every hit | ✅ | ✅ |
| The light in the dark places of Rome, the forest and the arenas | ✅ | 🟡 |
| The free mouse camera, and passing from the mouse to the controller | ✅ | ✅ |
| The mouse camera with your back to a wall and on ladders | ⬜ | ✅ |
| The chariot race with the mouse: view and steering, American disc | ✅ | ✅ |
| The mouse camera against the elephant, both discs | ⬜ | ✅ |
| The new start screen and its settings | ✅ | ✅ |
| With Vulkan, the picture after minimizing the window | ✅ |  |
| The game in a folder with accents, Cyrillic or Japanese letters | ✅ |  |
| FRAME RATE 50 | ✅ |  |
| REPORT A PROBLEM | ✅ |  |
| Vibration with a PS4 controller on a cable | 🟡 |  |
| English, French, German, Spanish and Italian: the screens of the chapters | ⬜ | 🟡 |

## Still to test

| What | By me | By the AIs |
|---|:---:|:---:|
| The Russian version with 2.9.6, and played to the end | ⬜ | ⬜ |
| Saves taken from PCSX2 | ⬜ | ⬜ |
| An Xbox or Switch controller (mine is a PS4 one) | ⬜ | ⬜ |
| A processor without AVX2 | ⬜ | ⬜ |
| Another PC: I have only one, some players have run it on theirs | ⬜ | ⬜ |
