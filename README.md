<p align="center"><img src="docs/look/hero.jpg" width="100%" alt="Shadow of Rome Recompiled"></p>

<h1 align="center">Shadow of Rome Recompiled</h1>

<p align="center">An unofficial PC version of Shadow of Rome (PS2, 2005), made by translating the game's own code into a Windows program, and played by hand to the end credits on the European and the American disc.<br>Up to 8 times the PS2's resolution, 60 frames per second, 4:3, 16:9 or 21:9. Sharper HUD and menus, a new lock-on, and a free camera with the mouse and the controller, even where the original game keeps the view fixed. Every key is yours to choose.</p>

<p align="center">
  <a href="../../releases/latest"><img src="https://img.shields.io/github/v/release/Korvonordico/shadow-of-rome-recompiled?label=release&color=e05d44" alt="release"></a>
  <a href="../../releases"><img src="https://img.shields.io/github/downloads/Korvonordico/shadow-of-rome-recompiled/total?label=downloads&color=e3a33a" alt="downloads"></a>
  <a href="../../stargazers"><img src="https://img.shields.io/github/stars/Korvonordico/shadow-of-rome-recompiled?style=flat&color=e3c27a" alt="stars"></a>
  <a href="../../commits"><img src="https://img.shields.io/github/last-commit/Korvonordico/shadow-of-rome-recompiled?label=last%20commit" alt="last commit"></a>
  <a href="../../issues"><img src="https://img.shields.io/github/issues/Korvonordico/shadow-of-rome-recompiled?label=issues" alt="open issues"></a>
  <img src="https://img.shields.io/badge/Windows-10%20%7C%2011%20x64-0078D6" alt="Windows 10 | 11 x64">
  <img src="https://img.shields.io/badge/DirectX-12%20%7C%2011-5C2D91" alt="DirectX 12 | 11">
  <img src="https://img.shields.io/badge/Vulkan-yes-AC162C" alt="Vulkan">
  <img src="https://img.shields.io/badge/discs-SLES--52950%20(PAL%3A%20EU%20%2B%20RU)%20%7C%20SLUS--20902%20(NTSC%3A%20US)-555555" alt="discs SLES-52950 (PAL: EU + RU) | SLUS-20902 (NTSC: US)">
  <img src="https://img.shields.io/badge/status-beta%20%C2%B7%20completable-yellowgreen" alt="status: beta, completable">
  <a href="https://github.com/ran-j/PS2Recomp"><img src="https://img.shields.io/badge/based%20on-PS2Recomp-8A2BE2" alt="based on PS2Recomp"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white" alt="C++ 20">
  <img src="https://img.shields.io/badge/build-CMake%20%2B%20Clang-064F8C?logo=cmake&logoColor=white" alt="build CMake + Clang">
  <a href="LICENSE"><img src="https://img.shields.io/badge/licence-GPL--3.0-blue" alt="licence GPL-3.0"></a>
  <a href="https://www.virustotal.com/gui/file/27a8ede35c279d6c7bf488354307ccd2f1a9700dc6e328f1366fa2f663c0e0ae"><img src="https://img.shields.io/badge/VirusTotal-0%20%2F%2065-2E8B57?logo=virustotal&logoColor=white" alt="VirusTotal: 0 of 65 on the 2.9.6 zip"></a>
  <a href="https://playported.com/ports/1643-shadow-of-rome/"><img src="https://playported.com/badge.svg" alt="Listed on PlayPorted" height="20"></a>
</p>

<p align="center">Version 2.9.6 · <a href="CHANGELOG.md">What changed</a></p>

<p align="center"><img src="docs/flags/en.svg" alt="English" title="English"> <img src="docs/flags/fr.svg" alt="Français" title="Français"> <img src="docs/flags/de.svg" alt="Deutsch" title="Deutsch"> <img src="docs/flags/it.svg" alt="Italiano" title="Italiano"> <img src="docs/flags/es.svg" alt="Español" title="Español"> <img src="docs/flags/ru.svg" alt="Русский" title="Русский"> <img src="docs/flags/us.svg" alt="United States" title="United States: the American disc"><br>The European disc has the game's texts in five languages: you choose one on the game's first screen. Since 2.8 the Russian translation of the same disc works too. The American disc (in English only) works too: see <a href="#supported-discs">Supported discs</a>.</p>

<p align="center">
  <a href="../../releases/latest"><b>⬇ Download</b></a> &nbsp;·&nbsp; <a href="#how-to-get-it-running">🎮 How to play</a> &nbsp;·&nbsp; <a href="#keys">⌨ Keys</a> &nbsp;·&nbsp; <a href="#whats-new-in-296">✨ What's new</a> &nbsp;·&nbsp; <a href="#what-was-tested">✅ Tested</a> &nbsp;·&nbsp; <a href="#credits-and-thanks">🙏 Thanks</a> &nbsp;·&nbsp; <a href="../../issues/new/choose">🐞 Report a problem</a>
</p>

<table>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/look/f-sharp.png" width="110" alt=""><br><b>SHARPER</b><br><sub>Up to 8 times the PS2 resolution<br>without blur and grain</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="33%"><img src="docs/look/f-smooth.png" width="110" alt=""><br><b>SMOOTH</b><br><sub>60 frames per second<br>drawn by your video card</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="33%"><img src="docs/look/f-wide.png" width="110" alt=""><br><b>WIDE</b><br><sub>16:9 and 21:9 with a wider view<br>played to the end</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
</table>

<a id="made-by"></a>
<h3 align="center">Made by one person and three AIs</h3>
<table>
<tr>
<td align="center" valign="top" width="50%"><b><a href="https://github.com/Korvonordico">Korvonordico</a></b><br><sub><i>Author</i></sub><br><sub>The idea, every decision<br>and the tests by hand</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><b>Claude</b><br><sub><i>Anthropic</i></sub><br><sub>Most of the code<br>and the final checks</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
<tr>
<td align="center" valign="top" width="50%"><b>GPT</b><br><sub><i>OpenAI</i></sub><br><sub>Parts of the code: lock-on<br>dot and mouse camera</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><b>Gemini</b><br><sub><i>Google</i></sub><br><sub>Test runs, reviews and<br>screens in 5 languages</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
</table>
<p align="center"><sub>GPT and Gemini joined with 2.9.6. <a href="#made-with-ai">How we work together</a></sub></p>

> [!IMPORTANT]
> **An unofficial fan project**, not affiliated with, endorsed or sponsored by Capcom.<br>
> **No game files are included or distributed.** You need your own copy of the game as an .iso file: the European disc (SLES-52950), its Russian translation, or the American disc (SLUS-20902).<br>
> Please don't ask for, or share, game files or disc images.

> [!WARNING]
> **The whole game has been played by hand to the end credits**, on the European and the American disc, but it is still a fan port tested on one PC.<br>
> You may find graphics glitches, crashes or parts that do not work: keep a separate save, and save often.<br>
> Found a problem? **SETTINGS > OPTIONS > REPORT A PROBLEM** makes a zip on your desktop with everything needed: [send it here](../../issues/new/choose).

<table>
<tr>
<td align="center" valign="top" width="50%"><img src="docs/start-menu.jpg" width="440" alt="The start screen: Start, Settings, Mods and Exit, the disc in use at the bottom left, the version at the bottom right"><br><b>START SCREEN</b><br><sub>New: inside the game,<br>no separate launcher</sub></td>
<td align="center" valign="top" width="50%"><img src="docs/start-settings.jpg" width="440" alt="The Settings page, Graphics: renderer, resolution, sharpness, antialiasing, screen, frame rate, post effects, field of view"><br><b>SETTINGS</b><br><sub>Every choice explained<br>on the same page</sub></td>
</tr>
</table>

## What this is

[Shadow of Rome](https://en.wikipedia.org/wiki/Shadow_of_Rome) is an action game made by Capcom for the PlayStation 2 in 2005. Agrippa's father is accused of murdering Caesar: Agrippa is forced to fight as a gladiator in the arenas, while his friend Octavianus sneaks through Rome to find out who really did it.

This project makes it run on a Windows PC as a normal program. **It is not an emulator:**

- **The game's own code runs on Windows.** A tool called [PS2Recomp](https://github.com/ran-j/PS2Recomp) reads the program from the disc and rewrites every instruction as C++, which is then built for Windows. This is called static recompilation.
- **Your video card draws the picture**, through the graphics part of the PS2 emulator [PCSX2](https://github.com/PCSX2/pcsx2).
- **The rest of the PS2** (sound chip, memory card, disc drive) is played by the runtime that comes with PS2Recomp, with [many fixes made here](patches/README.md).

The [download](../../releases/latest) holds only the program. The game's data stays on your own disc image: you pick it once with **INSERT DISC**, on the start screen. You can also [build everything yourself](#for-developers).

> [!NOTE]
> **Made in my free time**, with limited means: there are no deadlines, and I can't promise that every idea will arrive.<br>
> **Want to help?** Fork it, fix something, add something, make a mod: you don't need to ask first. Even a small mistake is worth an [issue](../../issues).

## Video: the PS2 original next to the PC port

<p align="center">
  <a href="https://www.youtube.com/watch?v=2GsRxUH3Ctk"><img src="https://img.youtube.com/vi/2GsRxUH3Ctk/maxresdefault.jpg" width="80%" alt="Video: Shadow of Rome on PS2 next to Shadow of Rome Recompiled on PC, the first arena side by side (opens YouTube)"></a>
</p>
<p align="center"><sub>The same first arena, played twice: PlayStation 2 on the left, PC on the right.<br>Click the picture to watch it on YouTube.</sub></p>

<p align="center"><img src="docs/look/sec-new.jpg" width="100%" alt="What's new"></p>

## What's new in 2.9.6

<table>
<tr>
<td align="center" valign="top" width="50%"><img src="docs/look/n-life.jpg" width="440" alt="The life bar and the weapon frame: stretched in 2.9.5, in their own shape in 2.9.6"><br><b>SHARPER HUD</b><br><sub>Life bar, frames and buttons<br>made 4 times bigger</sub></td>
<td align="center" valign="top" width="50%"><img src="docs/look/n-dot.jpg" width="440" alt="The enemy you lock on: four yellow wedges in 2.9.5, a small white dot in 2.9.6"><br><b>NEW LOCK-ON DOT</b><br><sub>Off in the original game,<br>now on by default</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="50%"><img src="docs/look/n-letters.jpg" width="440" alt="Save data up to this point: the same question in 2.9.5 and in 2.9.6"><br><b>NEW LETTERS</b><br><sub>Brown ink, light shadow:<br>easy to read</sub></td>
<td align="center" valign="top" width="50%"><img src="docs/look/n-crowd.jpg" width="440" alt="The crowd's gauge, stretched in 2.9.5, in its own shape in 2.9.6"><br><b>TRUE SHAPES</b><br><sub>On wide screens every piece<br>keeps its own shape</sub></td>
</tr>
</table>

**Picture**

- **The dotted light lines on rocks and ground are gone.** They showed up above 1x, most of all in the forest: this was the known problem of 2.9.5.
- **Wide screens:** the HUD, the parchments, the maps and the pause pages keep their shape at 16:9 and 21:9 instead of stretching. Full menu pages fade to black at the sides.
- **Sharper menus and HUD**, made 4 times bigger from your own disc at the first START: same drawing, same colours.
- **Dark places are easier to read**, one by one: forest, houses, caves, streets, shops and arenas.
- **CLEAN keeps the heat, the sun and its reflections** where the game has them, and the haze over the far side of the Circus Maximus.

> [!NOTE]
> **CLEAN is very clean, maybe too clean.** I would like to try some of the missing effects again, such as heat and dust, a few at a time, to see whether they fit or look out of place. If they work, the idea is to give each one a switch in SETTINGS. It is only an idea for now, with no date.<br>
> **POST EFFECTS** on **ORIGINAL** shows the game with all its effects.

**Playing**

- **New lock-on:** a small dot instead of the four yellow wedges, white, yellow, orange or red with the enemy's life. Four short lines flash on every hit, red on the last one. The original game keeps its lock-on marker off by default: I changed the code so that it is on from the start. A choice already in your save still wins. Soon after an enemy dies, the lock lets the body go and, if you keep holding, switches to another enemy in reach. While you hold the lock, the mouse wheel or the right stick (left or right) changes enemy. Locking on picks whoever is nearest to the middle of the screen, statues and birds too, and never somebody you cannot see. With a controller the camera stays on the enemy you lock, turns to the next one, and is free again when you let go. The hit lines also show without locking on, in the middle of the screen, when your blow hurts somebody or a statue (SETTINGS > CONTROLS > HIT MARKER).
- **Free camera** with the mouse and the controller, even with your back to a wall and on ladders. CONTROLS > CAMERA brings back the game's own views.
- **The chariot race:** the mouse turns the view all around the chariot, and you steer the same way wherever you are looking. On wide screens your life bar stays on the left, the map and the laps on the right.
- **No more fixed camera against Arcanus and the elephant:** the mouse now moves the view freely in these two fights as well.
- **New standard keys** for a new install: right click locks on. Your own keys stay as they are.
- **F12** takes a screenshot, **F6** shows or hides the frame counter.
- **Vibration** for the PS4 controller with a cable and for Xbox controllers (not tried on an Xbox one yet: mine is a PS4 one).

**Program**

- **Start screen and settings inside the game**, with a picture for the main graphics choices.
- **OPTIONS > SAVES** backs up and restores your saves.
- **OPTIONS > REPORT A PROBLEM** makes a zip with the logs on your desktop and opens the issue page.
- **MODS** gives you the game's pictures 4 times bigger, sorted by kind, and its letters: change them with any drawing program and the game uses yours.

**Fixed**

- With Vulkan the picture no longer shrinks or turns black after minimizing.
- The game starts from folders with accents, Cyrillic or Japanese letters in their name.
- FRAME RATE 50 works again.
- Subtitles are centred, line by line.
- With some keyboards and a PS4 controller plugged in, the window took 40 seconds to open: now it opens at once.

Everything, piece by piece, is in the [changelog](CHANGELOG.md).

<details>
<summary><b>Older versions: 2.9.5, 2.9.4, 2.9.3, 2.9.2, 2.9.1, 2.9, 2.8, 2.7, 2.6</b></summary>

## What's new in 2.9.5

- **New: GRAPHICS > POST EFFECTS, on CLEAN by default.** CLEAN no longer draws the game's full-screen filters (blur, depth of field, glow, the pale fog, grain): a sharper, clearer picture. The water, the fades between scenes and the dim fog of forests, rivers and caves stay (without that fog those places turn almost black). NO GRAIN is the old VIGNETTE OFF, ORIGINAL is the game as on the PS2. Thanks to [@Gabominated](https://github.com/Gabominated) for the idea, from the "Disable Post-Processing Effects" patch for PCSX2, and for the permission to use it ([Gabominated/PCSX2#36](https://github.com/Gabominated/PCSX2/issues/36)).
- **Fixed: the window stayed black after minimizing.** The picture now comes back when you restore it (tested by hand with DirectX 12; DirectX 11 and Vulkan checked by a test script).
- **The HD opening movie works with the American disc too.** It is the second file of this version (`ShadowOfRome-2.9.5-hd-opening-film.zip`, also on Nexus Mods), not part of the game package, because it is made from the game's own movie. The movie is the same on both discs, so one file serves both games.
- **New starting settings for a new install:** 6x, full screen, ReShade on, POST EFFECTS on CLEAN and new standard keys (○ on F, △ on Space, L1 on E, R2 on V, L3 on Z: see [Keys](#keys)). The package no longer contains `launcher.ini`, so unpacking it over an older folder keeps your own settings.
- **CONTROLS > KEYBOARD: RESET gives the new standard keys.** A `launcher.ini` from an older version keeps its own keys until you press RESET and then APPLY.
- **CONTROLS > CONTROLLER now finds PlayStation, Switch and other controllers, not only Xbox ones.** Before, with a PlayStation controller the page said NO CONTROLLER FOUND and a new button could be chosen only with ‹ ›; now you press it, and the page names the controller it found. (The game itself already read these controllers.)
- **Tested by hand:** the forest and the river of Chapter 1 with CLEAN, a fade between scenes, the HD opening movie and RESET with the American disc, the Russian version with this version's changes (it works), and seven controller buttons changed with a PS4 controller, saved and working in the game.
- **Known problem:** with UPSCALE FIX on NORMAL or PCSX2'S OLD FIX, thin dotted light lines can show along the edges of the rocks at 6x and 8x. The default, SPECIAL + NATIVE, shows the fewest of them.

## What's new in 2.9.4

- **The whole game played by hand to the end credits** (European disc).
- **Fixed: the HUD, the writing, the menus and the fog flickered** in some places of the last chapter.
- **Fixed in the European program too: huge, stretched people in the high arena's crowd.**
- **Hold Left Shift to walk** instead of running with the keyboard; L1 is Left Ctrl again.
- **F10 actor list for developers and modders** (on only with ACTOR LIST in the DEBUG page).
- **Known problem (already in 2.9.3):** after minimizing, the window can stay black; maximize it to get the picture back.

## What's new in 2.9.3

- **Chapters 1 and 2 played by hand from start to end, without any problem.** The game is still being tested: if you find a problem, please report it in the [issues](../../issues).
- **The American disc works** (NTSC, SLUS-20902). The launcher reads which disc your `.iso` is and starts the right program by itself: see [Supported discs](#supported-discs).
- **Fixed: the water in the Germanian Forest.** It showed a blurred, magnified copy of the screen instead of the forest's reflection. The cause was one instruction of the PS2's vector unit (`vclipw`, used to cut triangles at the screen's edge) translated differently from the console; it now works as on the PS2.
- **Huge, stretched people in the crowd of the high arena: fixed for the American disc only, not yet checked on screen.** Three vector instructions gave other numbers than the PS2 for very big values, a division by zero and the square root of a negative number; in the American program, `sor-usa.exe`, they now give the same as the console. The European program, `sor.exe` (it also runs the Russian version), was built before the fix and does not have it yet.
- **Sharper water with UPSCALE FIX on**: the half-size copy of the screen the water uses is no longer drawn at the PS2's resolution.
- **VIGNETTE OFF now also removes** the light fog close to the camera (the pale veil in the fort and in the caves), the depth of field (the double outline of far trees), the soft copy drawn over the picture in some caves, and the "focus" blur in the streets of Rome. The heat haze far away is left: it is part of the game's look.
- **UPSCALE FIX: new choice SPECIAL + NATIVE**: no double outlines far away and the torch glows in their place.
- **The OSD statistics are sharp again with ReShade on**: ReShade's effects are now applied before the statistics are drawn (DirectX 11 and 12).
- **The author's ReShade preset is the default** in the package (CAS, Cartoon, LumaSharpen, SMAA); RESHADE itself stays off until you turn it on in MODS.
- **New standard keys** (the author's layout: see [Keys](#keys)), and the keys 1 to 9, on the top row and on the keypad, can now be given to actions in CONTROLS > KEYBOARD.
- **While the game starts, the launcher shows what is happening** (starting, game code loaded, preparing the video card, with the seconds) and closes when the game's window appears.
- **New first-time settings:** the launcher now starts with the author's settings (4x, OSD on, full screen, texture packs on, ReShade off: see [The launcher](#settings)). Everything can be changed in the launcher.
- **The launcher's sounds and its falling ash** are now two buttons at its bottom left (a speaker and a flame), no longer rows in OPTIONS.
- **New pictures** on this page: the game's scenes, the launcher and the comparison of the PS2's resolution with 4x.

## What's new in 2.9.2

- **Fixed: with Vulkan, ReShade started even with RESHADE off**, when it was installed with ReShade's own setup for Vulkan games. Thanks to [@n0l4n666](https://github.com/n0l4n666).  

## What's new in 2.9.1

- **Fixed: FULL SCREEN in OPTIONS never stuck**: the game always started in a window. Thanks to [@Luger-git](https://github.com/Luger-git).  

## What's new in 2.9

Fixes from the tests of [@n0l4n666](https://github.com/n0l4n666), thanks! Everything in [CHANGELOG.md](CHANGELOG.md).

- **Fixed: ReShade stayed on after turning it off in the launcher.** Up to 2.8 the launcher copied `ReShade64.dll` as `dxgi.dll` next to `sor.exe` and removed the copy when RESHADE was off; for a tester the copy stayed and ReShade came back every time. Now nothing is copied: the game loads ReShade itself only when RESHADE is on (DirectX 11 and 12; never with Vulkan), and an old `dxgi.dll` left by 2.7 or 2.8 is removed. Tested in an empty folder with the 2.9 package: on changes the picture, off leaves it as the game draws it, and no `dxgi.dll` is made.
- **ReShade keys: F1 opens its menu** (it was Home, missing on small keyboards) **and F2 turns its effects off and on** while you play, to see the difference at once. The author's preset no longer has the Levels effect, which made the picture too dark on some screens.
- **First start: ReShade and the OSD are off.**
- **The black box (F9) saves real pictures with the video card too** (DirectX 12, DirectX 11 and Vulkan; in 2.8 they were empty).
- **The log no longer shows false sound "errors".**
- **More in the log for G-SYNC screens:** when the variable refresh is lost, and which program came in front of the game.
- **MODS > SAVE TEXTURES** (experimental, for mod makers): every texture the game uses is saved as a PNG in `textures\SLES-52950\dumps`, named as PCSX2 names them, so it can be redrawn and put in a pack. It slows the game down: leave it off to play. Texture packs were checked on the menus: replaced pictures of any size, and transparency (the PS2's scale: 128 is solid, 64 half, 0 none).
- **A texture pack can also replace the films** with MP4 files (`movies\movie-<number>.mp4`; the log says each film's number).
- **600 effects** in the list of the video card's effects made at the start (from 564).

## What's new in 2.8

- **The Russian version works.** The Russian translation of the European disc (SLES-52950) keeps the game's code exactly as it is and changes only the texts and the list of where the files are on the disc. The launcher used to refuse it; now it accepts the European disc and translations made the same way. Played by hand on one Russian disc. Thanks to [@Luger-git](https://github.com/Luger-git) for the request ([#5](../../issues/5)).

## What's new in 2.7

- **ReShade comes with the game** (MODS > RESHADE, off at first). On, it adds colours and filters to the picture with DirectX 12 or 11. With Vulkan the ReShade in the package does not work: use DirectX 12 or 11. A ReShade installed separately with ReShade's own setup can still start with Vulkan; since 2.9.2, RESHADE off turns it off. In the game **F1** opens its menu (Home up to 2.8) and **F2** turns its effects off and on again. It starts with the author's preset (`ShadowOfRome.ini`): change anything, save your own presets and share them, or add effects downloaded from the internet to the `reshade-shaders` folder, as with any other game. Since 2.9 the game loads `ReShade64.dll` by itself only when RESHADE is on, so turning it off always works; versions 2.7 and 2.8 put a copy named `dxgi.dll` next to the game instead, which could stay behind when RESHADE was turned off: 2.9 removes that old copy at its first start.
- **Smaller writing in the launcher's pages**, so the longer pages are less crowded.
- The list of the video card's effects made at the start grew to 564.

## What's new in 2.6

- **Smoother play at 60 frames per second.** The PS2's VU1 programs, which turn the models into triangles, now run in PCSX2's recompiler (microVU), through the kzvu library of the [Killzone port](https://github.com/drakolordx7/KillzoneRecomp): 2.7 times faster than before. Compared program by program on 389,737 programs: no difference in the pictures.
- **Fewer stutters:** the pictures keep in step with the screen without waiting one refresh too many, G-SYNC and FreeSync screens are recognised by themselves, and the video card's effects are made at the start instead of in the middle of play. In my tests on a FreeSync screen, 98 to 99% of the pictures came on time.
- **FIELD OF VIEW** (GRAPHICS): the playing camera sees wider, up to +30%. The movies and the game's own scenes stay as they are.
- **SMOOTH AUDIO** (OPTIONS): when the game is late, the sound stretches a little instead of crackling, with SoundTouch. The sound no longer slows down in the pause menu.
- **Crouching (L2), the mouse turns the view** as when standing.
- **A sharper picture:** a soft double outline seen at 4x and 8x on the characters and on far trees is gone (UPSCALE FIX "special", in SPEED TESTS).
- **Running in a diagonal** with a controller no longer turns into a slow walk. Thanks to [@n0l4n666](https://github.com/n0l4n666) for the report.
- **The OSD now shows** the frames a second and the video card's statistics (it never did, 2.5 included).

All the details: [CHANGELOG](CHANGELOG.md).

</details>

## Screenshots

<p align="center">
  <img src="docs/look/compare-1x-8x.svg" width="100%" alt="The same moment in a square of Rome, on the left as on the PS2 (1x), on the right drawn by the video card at 8x">
</p>
<p align="center"><sub>The same moment of the game, real pictures from this port: on the left as on the PS2 (1x), on the right drawn by the video card at 8x. The line moves by itself.</sub></p>

More pictures of the port, at 8x in 21:9:

<p align="center">
  <img src="docs/look/g-1.jpg" width="100%" alt="A temple in Rome, two legionaries on its steps">
</p>
<p align="center">
  <img src="docs/look/g-2.jpg" width="49%" alt="A street shop in Rome">
  <img src="docs/look/g-3.jpg" width="49%" alt="A room with bread on the shelves">
</p>
<p align="center">
  <img src="docs/look/g-4.jpg" width="49%" alt="People talking in a street of Rome">
  <img src="docs/look/g-5.jpg" width="49%" alt="A legionary on guard by a door">
</p>
<p align="center">
  <img src="docs/look/g-6.jpg" width="100%" alt="A hall with a statue and paintings">
</p>

<p align="center"><img src="docs/look/sec-play.jpg" width="100%" alt="How to play"></p>

<table>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/look/step-1.jpg" width="440" alt="Step 1: unzip the package and double-click sor.exe"></td>
<td align="center" valign="top" width="33%"><img src="docs/look/step-2.jpg" width="440" alt="Step 2: choose INSERT DISC and pick your own .iso file"></td>
<td align="center" valign="top" width="33%"><img src="docs/look/step-3.jpg" width="440" alt="Step 3: press START and play"></td>
</tr>
</table>

<p align="center"><b>Minimum requirements:</b> Windows 10 or 11, 64-bit &middot; a processor with SSE4.1 (nearly every PC since about 2009) &middot; a video card with DirectX 11 or newer &middot; the <a href="https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist">Microsoft Visual C++ Redistributable</a> (x64) &middot; your own <code>.iso</code> of the game.<br><sub>Tested on one PC only: if it does not start on yours, please <a href="../../issues">open an issue</a>.</sub></p>

## How to get it running

1. **Download** `ShadowOfRome-2.9.6-windows.zip` from the [Releases](../../releases/latest) page and unpack it into a folder of its own (right-click the file, "Extract all").
2. **Double-click `sor.exe`**, whichever disc you have. If Windows warns that the program is not known, choose "More info", then "Run anyway".
3. **Choose INSERT DISC**, at the bottom left, and pick your `.iso` file. If you only have the disc, first copy it to an `.iso` with a disc copying program, on a PC with a DVD drive.
4. **Press START.** Only the first time, the game makes its sharper menus from your disc (about half a minute, longer on a slow PC) and prepares the video card's effects (about 20 seconds): it has not frozen.

Keep the `.iso` where it is: the game reads its large files from it while you play. Or choose **INSTALL**: it copies everything into a folder you pick (4.8 GB free), and the `.iso` is no longer needed.

> [!TIP]
> If the game is slow on your PC, open **SETTINGS > GRAPHICS** and lower RESOLUTION first (6x and 8x need a strong video card), then SHARPNESS.

> [!NOTE]
> **Coming from an older version?** Unpack the new one into a new folder, then choose **SETTINGS > OPTIONS > SAVES > FROM AN OLD FOLDER**: your saves come over.<br>
> At every START the game also keeps a copy of your saves in `saves-backup`: **PUT BACK** brings one back.

## Supported discs

<table>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/flags/en.svg" height="18" alt="EN"> <img src="docs/flags/fr.svg" height="18" alt="FR"> <img src="docs/flags/de.svg" height="18" alt="DE"> <img src="docs/flags/it.svg" height="18" alt="IT"> <img src="docs/flags/es.svg" height="18" alt="ES"><br><b>EUROPEAN</b><br><sub>PAL, SLES-52950<br>five languages, 60 or 50 fps</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="33%"><img src="docs/flags/us.svg" height="18" alt="US"><br><b>AMERICAN</b><br><sub>NTSC, SLUS-20902<br>English only, 60 fps</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="33%"><img src="docs/flags/ru.svg" height="18" alt="RU"><br><b>RUSSIAN</b><br><sub>Fan translation of<br>the European disc</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
</table>

You don't have to choose a program: the game reads the disc's code from your `.iso` and starts the right one. Any other disc, for example the Japanese one, gets a clear message and does not start.

- **Saves:** each disc keeps its own memory card, in `disco` or `disco-usa`.
- **Texture packs:** each disc has its own folder, `textures\SLES-52950\replacements` or `textures\SLUS-20902\replacements`.
- **The Russian version** was last tried with 2.9.5, not yet with 2.9.6.

<p align="center"><img src="docs/look/sec-keys.jpg" width="100%" alt="Keys and settings"></p>

## Keys

The keyboard and the mouse always work, with or without a controller connected. These are the standard keys; every one can be changed in **SETTINGS > CONTROLS > KEYBOARD**, with a key, a mouse button or the wheel:

<p align="center"><img src="docs/controller-keys.svg" width="90%" alt="The PS2 controller with the keyboard and mouse key for each button"></p>

<details>
<summary>The same as a table</summary>

| PS2 | Keyboard and mouse |
|---|---|
| <img src="docs/ps2/dpad.svg" height="28" alt="D-pad"> D-pad | <img src="docs/keys/1.svg" height="24" alt="1"> <img src="docs/keys/2.svg" height="24" alt="2"> <img src="docs/keys/3.svg" height="24" alt="3"> <img src="docs/keys/4.svg" height="24" alt="4"> on the top row (up, down, left, right), or the arrow keys <img src="docs/keys/up.svg" height="24" alt="↑"> <img src="docs/keys/down.svg" height="24" alt="↓"> <img src="docs/keys/left.svg" height="24" alt="←"> <img src="docs/keys/right.svg" height="24" alt="→"> |
| <img src="docs/ps2/lstick.svg" height="28" alt="Left stick"> Left stick | <img src="docs/keys/w.svg" height="24" alt="W"> <img src="docs/keys/a.svg" height="24" alt="A"> <img src="docs/keys/s.svg" height="24" alt="S"> <img src="docs/keys/d.svg" height="24" alt="D"> |
| <img src="docs/ps2/rstick.svg" height="28" alt="Right stick"> Right stick (the camera) | The mouse, or <img src="docs/keys/i.svg" height="24" alt="I"> <img src="docs/keys/j.svg" height="24" alt="J"> <img src="docs/keys/k.svg" height="24" alt="K"> <img src="docs/keys/l.svg" height="24" alt="L"> |
| <img src="docs/ps2/l3.svg" height="28" alt="L3"> <img src="docs/ps2/r3.svg" height="28" alt="R3"> (pressing the sticks) | <img src="docs/keys/v.svg" height="24" alt="V"> / <img src="docs/keys/x.svg" height="24" alt="X"> |
| <img src="docs/ps2/cross.svg" height="28" alt="Cross"> | <img src="docs/keys/left-mouse-button.svg" height="24" alt="Left mouse button"> |
| <img src="docs/ps2/circle.svg" height="28" alt="Circle"> | <img src="docs/keys/f.svg" height="24" alt="F"> |
| <img src="docs/ps2/square.svg" height="28" alt="Square"> | <img src="docs/keys/q.svg" height="24" alt="Q"> |
| <img src="docs/ps2/triangle.svg" height="28" alt="Triangle"> | <img src="docs/keys/space.svg" height="24" alt="Space"> |
| <img src="docs/ps2/l1.svg" height="28" alt="L1"> <img src="docs/ps2/r1.svg" height="28" alt="R1"> | <img src="docs/keys/e.svg" height="24" alt="E"> / <img src="docs/keys/right-mouse-button.svg" height="24" alt="Right mouse button"> |
| <img src="docs/ps2/l2.svg" height="28" alt="L2"> <img src="docs/ps2/r2.svg" height="28" alt="R2"> | <img src="docs/keys/c.svg" height="24" alt="C"> / <img src="docs/keys/left-ctrl.svg" height="24" alt="Left Ctrl"> |
| <img src="docs/ps2/start.svg" height="28" alt="Start"> | <img src="docs/keys/esc.svg" height="24" alt="Esc"> |
| <img src="docs/ps2/select.svg" height="28" alt="Select"> | <img src="docs/keys/tab.svg" height="24" alt="Tab"> |

</details>

While you play:

<p align="center"><img src="docs/keyboard-keys.svg" width="90%" alt="The keyboard and mouse: every key the game uses and what it does"></p>

<details>
<summary>The same as a table (with the mouse and the free camera keys)</summary>

| Key | What it does |
|---|---|
| Click in the window | The mouse turns the camera (MOUSE LOOK on) |
| <img src="docs/keys/alt.svg" height="24" alt="Alt"> | Frees the mouse pointer |
| <img src="docs/keys/left-shift.svg" height="24" alt="Left Shift"> (hold) | Walk instead of run, with the keyboard (WALK in CONTROLS, KEYBOARD) |
| <img src="docs/keys/f11.svg" height="24" alt="F11">, or <img src="docs/keys/alt.svg" height="24" alt="Alt">+<img src="docs/keys/enter.svg" height="24" alt="Enter"> | Full screen on and off |
| <img src="docs/keys/f8.svg" height="24" alt="F8"> | Free camera, if it is on in DEBUG: the game stops and you fly around with the mouse and W A S D, Q / E, Shift faster. Ctrl+1 to 9 saves a place, 1 to 9 goes back to it (only while the free camera is on: otherwise 1 to 9 are free for your own keys) |
| <img src="docs/keys/f1.svg" height="24" alt="F1"> | ReShade's menu, when RESHADE is on in MODS |
| <img src="docs/keys/f2.svg" height="24" alt="F2"> | ReShade's effects off and on again |
| <img src="docs/keys/f3.svg" height="24" alt="F3"> | A test tool: what the game draws in the next 4 frames is saved in a text file in the game folder (only with GRAPHICS set to PROCESSOR) |
| <img src="docs/keys/f9.svg" height="24" alt="F9"> | The black box: saves the last pictures and a short report in the `blackbox` folder, to attach to a bug report |
| <img src="docs/keys/f10.svg" height="24" alt="F10"> | A test tool, if ACTOR LIST is on in DEBUG: writes the list of the people, enemies, weapons and objects in the area, with their positions, to `attori.txt` in the game folder (a copy of each list goes to the `actor-lists` folder) |
| <img src="docs/keys/f6.svg" height="24" alt="F6"> | The frame counter, on and off |
| <img src="docs/keys/f7.svg" height="24" alt="F7"> | The polygons drawn as wires, on and off, if WIREFRAME is on in DEBUG (DirectX 11 only) |
| <img src="docs/keys/f12.svg" height="24" alt="F12"> | A photo of the game, sharp at the resolution it is drawn at, in the `photos` folder (a short sound says it was taken). If the engine panel is on in DEBUG, F12 opens the panel instead |

</details>

> [!TIP]
> In the KEYBOARD page Delete leaves an action with no key and Backspace cancels.

On the controller every button can be changed too (**SETTINGS > CONTROLS > CONTROLLER**): choose a row and press the new button, on an Xbox, PlayStation, Switch or another controller, or change it with ‹ ›.

In most menus ✕ confirms and △ goes back. Some menus read only the D-pad, so use the arrow keys there.

Move with W A S D, and hold Left Shift to walk instead of running. The arrow keys are the D-pad: in the game they drop your helmet and weapons. R3 centres the camera behind Agrippa.

## Settings

Everything is on the start screen, and every row explains itself on the right. A page saves only with **APPLY**.

<table>
<tr>
<td align="center" valign="top" width="50%"><img src="docs/start-graphics.jpg" width="440" alt="The GRAPHICS page"><br><b>GRAPHICS</b><br><sub>Resolution up to 8x, screen shape,<br>frame rate, effects, field of view</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><img src="docs/start-options.jpg" width="440" alt="The OPTIONS page"><br><b>OPTIONS</b><br><sub>Window or full screen, volume,<br>saves, updates, report a problem</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
<tr>
<td align="center" valign="top" width="50%"><img src="docs/start-controls.jpg" width="440" alt="The CONTROLS page"><br><b>CONTROLS</b><br><sub>Camera, mouse speed,<br>vibration, every button</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><img src="docs/start-keyboard.jpg" width="440" alt="The KEYBOARD page with the starting keys"><br><b>KEYBOARD</b><br><sub>Any key, mouse button<br>or the wheel</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
<tr>
<td align="center" valign="top" width="50%"><img src="docs/start-mods.jpg" width="440" alt="The MODS page"><br><b>MODS</b><br><sub>Texture packs, ReShade,<br>your own pictures and letters</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><img src="docs/start-debug.jpg" width="440" alt="The DEBUG page"><br><b>DEBUG</b><br><sub>Cheats and test tools:<br>use a separate save</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
</table>

> [!TIP]
> **Slow on your PC?** Lower RESOLUTION first, then SHARPNESS. The first start uses 6x, in a window.

<details>
<summary><b>The files the game writes</b></summary>

| File or folder | What is in it |
|---|---|
| `launcher.ini` | Your choices and keys. Delete it to go back to the starting ones |
| `saves-backup` | A copy of your saves, made at every START |
| `logs` | The last 5 games. **REPORT A PROBLEM** puts them in one zip, without your Windows user name |
| `photos` | The pictures you take with F12 |
| `blackbox` | What F9 saves for a bug report |
| `gpu-data` | The video card's effects, made at the first start |

</details>

## Mods (experimental)

**Anyone can change how the game looks, without programming.** Every picture the game draws (the HUD, the menus, the weapons, the characters, the world) and every letter is a file that can be replaced.

> [!WARNING]
> **This is a preview of the mod kit.** It works in my tests, but it is still being set up: the steps and the page may change.

<table>
<tr>
<td align="center" valign="top" width="50%"><img src="docs/look/mod-page.jpg" width="440" alt="The MODS page of the start screen: a picture of the HUD between two arrows, with EDIT, REPLACE and ORIGINAL under it"><br><b>THE MODS PAGE</b><br><sub>Choose a kind of picture, then<br>EDIT, REPLACE or ORIGINAL</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><img src="docs/look/mod-letters.jpg" width="440" alt="The MODS page of the start screen: the list of the game's fonts, with EDIT and ORIGINAL"><br><b>THE LETTERS</b><br><sub>Every font of the game,<br>one picture for each letter</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
<tr>
<td align="center" valign="top" width="50%"><img src="docs/look/mod-before.jpg" width="440" alt="The life bar of the game, a grey metal sword"><br><b>BEFORE</b><br><sub>The life bar<br>as it is in 2.9.6</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><img src="docs/look/mod-after.jpg" width="440" alt="The same life bar redrawn as a gold and red sword, shown in the game"><br><b>AFTER</b><br><sub>The same moment with one<br>picture of the kit redrawn</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
</table>

1. On the start screen open **MODS**, set **SAVE TEXTURES** to ON and play the part you want to change: the game saves the pictures it shows. Then turn it off, because it slows the game down.
2. Go back to **MODS > MODS** and choose a kind of picture. **EDIT** opens a folder with those pictures, 4 times bigger.
3. Open one in a drawing program, change it and save it with the same name.
4. Press **START**: the game draws yours. **ORIGINAL** brings the game's own back, and your drawings are only put aside.

> [!TIP]
> Paint is enough for a picture without see-through parts. For the others use a program that keeps transparency: Paint.NET, GIMP, Krita or Photoshop.

## Roadmap

**The aim is a more modern Shadow of Rome that stays close to the original:** a kind of unofficial remaster, with a better picture, better controls and the comforts of a game of today. I would like to do this game justice, and to make it fun for anyone who plays it now.

- **You can turn it off.** What I add to change how the game looks or plays should have its own switch in SETTINGS, so those who want the game of 2005 can keep it.
- **Nothing is final.** Every idea is an experiment: it can be changed, redone or taken out, more than once, after what players say about it.
- **I listen.** I choose the direction, but the list also grows with the problems and the ideas people send, and with what I notice while I play.

<p align="center"><img src="docs/look/road-total.svg" width="100%" alt="99 of 115 ideas done, 7 started, 9 to try"></p>
<p align="center"><img src="docs/look/road-line.svg" width="100%" alt="How many things each version added, from the first steps to 2.9.6"></p>

<table>
<tr><td colspan="3"><img src="docs/look/road-first.svg" width="860" alt="First steps: 30 October to 5 November 2026"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>THE GAME STARTS</b><br>Up to the menu, and every menu works</sub></td><td width="33%" valign="top"><sub>✅ <b>THE FIRST ARENA</b><br>In 3D, on the PC</sub></td><td width="33%" valign="top"><sub>✅ <b>FULL SPEED</b><br>From the menu to the first fight</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>KEYBOARD AND SOUND</b><br>Real key presses, voices and effects</sub></td><td width="33%" valign="top"><sub>✅ <b>MUSIC AND MOVIES</b><br>All played by the game itself</sub></td><td width="33%" valign="top"><sub>✅ <b>SAVES</b><br>Save and load, as on the PS2</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>FREEZES FIXED</b><br>First Match and City Arena</sub></td><td width="33%" valign="top"><sub>✅ <b>THE ARENA FLOOR</b><br>No more grey hole in the sand</sub></td><td width="33%" valign="top"><sub>✅ <b>READY TO PLAY</b><br>A package, nothing to build</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-1-9.svg" width="860" alt="Version 1.9: 6 November 2026"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>YOUR VIDEO CARD DRAWS</b><br>DirectX 12, DirectX 11 or Vulkan</sub></td><td width="33%" valign="top"><sub>✅ <b>60 FRAMES PER SECOND</b><br>The game's own 60 Hz mode</sub></td><td width="33%" valign="top"><sub>✅ <b>STEADY MOVEMENT</b><br>VSYNC, and no more jumping lines</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>SHARPNESS</b><br>Three levels to choose from</sub></td><td width="33%" valign="top"><sub>✅ <b>16:9 AND 21:9</b><br>With a wider view while you play</sub></td><td width="33%" valign="top"><sub>✅ <b>FULL SCREEN</b><br>F11 at any moment</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>VOICES IN TIME</b><br>They no longer run ahead of the lips</sub></td><td width="33%" valign="top"><sub>✅ <b>RIGHT SHADOWS</b><br>No more dark stripes on the floor</sub></td><td width="33%" valign="top"><sub>✅ <b>TEXTURE PACKS</b><br>As in PCSX2</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-2-5.svg" width="860" alt="Version 2.5: 10 November 2026"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>MOVIES IN TIME</b><br>Picture and sound together at 60</sub></td><td width="33%" valign="top"><sub>✅ <b>SKIP ANY MOVIE</b><br>START, even the first time</sub></td><td width="33%" valign="top"><sub>✅ <b>EVERY KEY YOURS</b><br>Keyboard and controller</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>MOUSE CAMERA</b><br>Direct, as in a PC game</sub></td><td width="33%" valign="top"><sub>✅ <b>MOUSE BUTTONS</b><br>And the wheel, for any action</sub></td><td width="33%" valign="top"><sub>✅ <b>TOGGLE</b><br>One press instead of holding</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>6X AND 8X</b><br>Up to 8 times the PS2 resolution</sub></td><td width="33%" valign="top"><sub>✅ <b>SMOOTH EDGES</b><br>Antialiasing, on or off</sub></td><td width="33%" valign="top"><sub>✅ <b>NO GRAIN</b><br>The film grain can be turned off</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>ALT+TAB FIXED</b><br>The picture no longer stays black</sub></td><td width="33%" valign="top"><sub>✅ <b>VOLUME</b><br>Music and effects, one by one</sub></td><td width="33%" valign="top"><sub>✅ <b>DEBUG PAGE</b><br>Cheats and tools for testing</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>FLYING CAMERA</b><br>Stop the game and look around</sub></td><td width="33%" valign="top"><sub>✅ <b>BLACK BOX</b><br>F9 saves what went wrong</sub></td><td width="33%" valign="top"><sub>✅ <b>UPDATES</b><br>Tells you when a new version is out</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-2-6.svg" width="860" alt="Version 2.6: 10 November 2026"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>FASTER 3D</b><br>2.7 times faster on the same scene</sub></td><td width="33%" valign="top"><sub>✅ <b>FEWER STUTTERS</b><br>Pictures better in step with the screen</sub></td><td width="33%" valign="top"><sub>✅ <b>G-SYNC AND FREESYNC</b><br>Recognised without setting anything</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>EFFECTS READY</b><br>Made at the start, not while you play</sub></td><td width="33%" valign="top"><sub>✅ <b>SMOOTH AUDIO</b><br>No gaps when the game is late</sub></td><td width="33%" valign="top"><sub>✅ <b>FIELD OF VIEW</b><br>Up to 30% wider</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>CROUCHING</b><br>The mouse turns the view there too</sub></td><td width="33%" valign="top"><sub>✅ <b>DIAGONAL RUN</b><br>It no longer becomes a slow walk</sub></td><td width="33%" valign="top"><sub>✅ <b>SOUND IN PAUSE</b><br>It no longer slows down</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>FPS COUNTER</b><br>Speed on screen, when you want it</sub></td><td width="33%" valign="top"><sub>✅ <b>CLEAN OUTLINES</b><br>No double edge at 4x and 8x</sub></td><td width="33%" valign="top"><sub>✅ <b>SPEED TESTS</b><br>To find what slows a PC down</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-2-7.svg" width="860" alt="Versions 2.7 to 2.9.2: 10 to 12 November 2026"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>RESHADE</b><br>Colours and filters, in the package</sub></td><td width="33%" valign="top"><sub>✅ <b>RESHADE KEYS</b><br>F1 the menu, F2 on and off</sub></td><td width="33%" valign="top"><sub>✅ <b>RESHADE OFF</b><br>It really stays off, Vulkan too</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>RUSSIAN VERSION</b><br>The fan translation starts</sub></td><td width="33%" valign="top"><sub>✅ <b>SAVE TEXTURES</b><br>The game's pictures, to redraw them</sub></td><td width="33%" valign="top"><sub>✅ <b>YOUR OWN MOVIES</b><br>A pack can replace the films</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>FULL SCREEN KEPT</b><br>The game remembers it</sub></td><td width="33%" valign="top"><sub>✅ <b>BLACK BOX PICTURES</b><br>Real ones with the video card too</sub></td><td width="33%" valign="top"><sub>✅ <b>CLEARER LOGS</b><br>No more false sound errors</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-2-9-3.svg" width="860" alt="Version 2.9.3: 14 November 2026"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>AMERICAN DISC</b><br>The second disc that works</sub></td><td width="33%" valign="top"><sub>✅ <b>FOREST WATER</b><br>The reflections are right</sub></td><td width="33%" valign="top"><sub>✅ <b>SHARPER WATER</b><br>And fewer blurred copies</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>CLEARER VIEW</b><br>No near fog, if you don't want it</sub></td><td width="33%" valign="top"><sub>✅ <b>MORE KEYS</b><br>1 to 9 and the arrows too</sub></td><td width="33%" valign="top"><sub>✅ <b>START MESSAGES</b><br>You see what the game is doing</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-2-9-4.svg" width="860" alt="Version 2.9.4: 17 November 2026"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>PLAYED TO THE END</b><br>European disc, up to the credits</sub></td><td width="33%" valign="top"><sub>✅ <b>FLICKER GONE</b><br>HUD, words and fog, last chapter</sub></td><td width="33%" valign="top"><sub>✅ <b>PEOPLE IN THE CROWD</b><br>No longer huge and stretched</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>A KEY TO WALK</b><br>Hold Left Shift</sub></td><td width="33%" valign="top"><sub>✅ <b>LIST OF THE AREA</b><br>F10, for testers and mod makers</sub></td><td width="33%" valign="top"><sub>✅ <b>BETTER BLACK BOX</b><br>Fewer false alarms</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-2-9-5.svg" width="860" alt="Version 2.9.5: 18 November 2026"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>CLEAN PICTURE</b><br>No blur, no glow, no grain</sub></td><td width="33%" valign="top"><sub>✅ <b>AFTER MINIMIZING</b><br>The picture comes back</sub></td><td width="33%" valign="top"><sub>✅ <b>HD OPENING MOVIE</b><br>An optional file, for both discs</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>MORE CONTROLLERS</b><br>PlayStation ones too, by name</sub></td><td width="33%" valign="top"><sub>✅ <b>RESET KEYS</b><br>Back to the starting ones</sub></td><td width="33%" valign="top"><sub>✅ <b>STARTING SETTINGS</b><br>Ready to play at 6x</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-2-9-6.svg" width="860" alt="Version 2.9.6: this version"></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>TRUE SHAPES</b><br>Nothing stretched at 16:9 and 21:9</sub></td><td width="33%" valign="top"><sub>✅ <b>SHARP MENUS AND HUD</b><br>4 times bigger, from your disc</sub></td><td width="33%" valign="top"><sub>✅ <b>NEW LETTERS</b><br>In every language</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>NEW SKIES</b><br>In many places, you can remove them</sub></td><td width="33%" valign="top"><sub>✅ <b>DARK PLACES</b><br>Easier to read, one by one</sub></td><td width="33%" valign="top"><sub>✅ <b>DOTTED LIGHT LINES</b><br>Gone from rocks and ground</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>CENTRED SUBTITLES</b><br>Line by line</sub></td><td width="33%" valign="top"><sub>✅ <b>SUN AND HEAT</b><br>CLEAN keeps them</sub></td><td width="33%" valign="top"><sub>✅ <b>CIRCUS HAZE</b><br>The far side fades, as it should</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>FREE CAMERA</b><br>Mouse and controller, everywhere</sub></td><td width="33%" valign="top"><sub>✅ <b>WALLS AND LADDERS</b><br>The mouse is free there too</sub></td><td width="33%" valign="top"><sub>✅ <b>CHARIOT RACE</b><br>Look around while you steer</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>ARCANUS, THE ELEPHANT</b><br>Free mouse in these fights</sub></td><td width="33%" valign="top"><sub>✅ <b>LOCK-ON CAMERA</b><br>It follows the enemy again</sub></td><td width="33%" valign="top"><sub>✅ <b>LOCK-ON DOT</b><br>Small, with the colour of his life</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>HIT FLASH</b><br>On every hit, red on the last one</sub></td><td width="33%" valign="top"><sub>✅ <b>VIBRATION</b><br>With a PS4 controller on a cable</sub></td><td width="33%" valign="top"><sub>✅ <b>COLOUR BUTTONS</b><br>The PlayStation symbols</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>ONE PROGRAM</b><br>Start screen and settings inside</sub></td><td width="33%" valign="top"><sub>✅ <b>INSTALL</b><br>Then the .iso is not needed</sub></td><td width="33%" valign="top"><sub>✅ <b>SAFE SAVES</b><br>A copy at every START</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>REPORT A PROBLEM</b><br>One zip with everything</sub></td><td width="33%" valign="top"><sub>✅ <b>PHOTOS</b><br>F12, and F6 for the counter</sub></td><td width="33%" valign="top"><sub>✅ <b>ANY FOLDER</b><br>Accents, Cyrillic, Japanese</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅ <b>FASTER START</b><br>No more 40 seconds of waiting</sub></td><td width="33%" valign="top"><sub>✅ <b>VULKAN FIXED</b><br>The picture after minimizing</sub></td><td width="33%" valign="top"><sub>✅ <b>50 FPS FIXED</b><br>For the European disc</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-next.svg" width="860" alt="On the way to 3.0: 6 started, 3 to try"></td></tr>
<tr><td width="33%" valign="top"><sub>🟡 <b>MENUS REBUILT</b><br>Best quality, same look</sub></td><td width="33%" valign="top"><sub>🟡 <b>BETTER LIGHT</b><br>First the torch that gives no light</sub></td><td width="33%" valign="top"><sub>🟡 <b>MOVIES REMADE</b><br>HD and wide, the opening is out</sub></td></tr>
<tr><td width="33%" valign="top"><sub>🟡 <b>MOD KIT</b><br>It works in my tests, being set up</sub></td><td width="33%" valign="top"><sub>🟡 <b>RUSSIAN VERSION</b><br>To try again with 2.9.6</sub></td><td width="33%" valign="top"><sub>🟡 <b>SMALL LEFTOVERS</b><br>Tutorial book, HUD in an alert</sub></td></tr>
<tr><td width="33%" valign="top"><sub>⬜ <b>FLOORS AND ROCKS</b><br>New ones, in high quality</sub></td><td width="33%" valign="top"><sub>⬜ <b>MORE LANGUAGES</b><br>The start screen is in English</sub></td><td width="33%" valign="top"><sub>⬜ <b>VIBRATION, NO CABLE</b><br>Over Bluetooth, PS4 controller</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/road-try.svg" width="860" alt="Experiments: 1 started, 6 to try"></td></tr>
<tr><td width="33%" valign="top"><sub>🟡 <b>MODERN MENUS AND HUD</b><br>Another look to choose</sub></td><td width="33%" valign="top"><sub>⬜ <b>BETTER COMBAT</b><br>More control over your attacks</sub></td><td width="33%" valign="top"><sub>⬜ <b>HIT-STOP</b><br>A very short freeze on every hit</sub></td></tr>
<tr><td width="33%" valign="top"><sub>⬜ <b>SOUND ON EVERY HIT</b><br>To feel it better</sub></td><td width="33%" valign="top"><sub>⬜ <b>MORE EFFECTS</b><br>Heat, dust, sun rays, if they fit</sub></td><td width="33%" valign="top"><sub>⬜ <b>EXTREME MODE</b><br>For veterans: enemies that adapt to you</sub></td></tr>
<tr><td width="33%" valign="top"><sub>⬜ <b>PLAYERS' MODS</b><br>The best ones, on this page</sub></td><td></td><td></td></tr>
</table>

✅ done &nbsp;·&nbsp; 🟡 started &nbsp;·&nbsp; ⬜ to try

This is everything added since the first release, and what comes after. There are no dates: what is left may arrive in any version from 2.9.7 to 3.0, I can't say which, and some of it may never arrive.

Would you like something else, or is something not to your taste? Please [tell me](../../issues/new/choose).

<p align="center"><img src="docs/look/sec-tests.jpg" width="100%" alt="Tested"></p>

## What was tested

<p align="center"><img src="docs/status-map.svg" width="100%" alt="Status map: the four chapters of the European disc played to the end; the American disc played to the end; the parts of the PS2 rebuilt on PC, with sound and controllers not fully checked"></p>
<p align="center"><img src="docs/look/test-total.svg" width="100%" alt="126 of 131 tests done"></p>
<p align="center"><img src="docs/look/test-line.svg" width="100%" alt="How many tests at each version, from the first days to 2.9.6"></p>

👤 by me, by hand &nbsp;·&nbsp; 🤖 by the AIs &nbsp;·&nbsp; ✅ done &nbsp;·&nbsp; 🟡 only in part &nbsp;·&nbsp; ⬜ not yet

**👤** means that I played it and looked. **🤖** means a program that drives hidden copies of the game, or pictures checked by the AIs: it finds crashes and wrong words, but it does not play like a person. Where there is only 🤖, I have not tried it myself.

<table>
<tr><td colspan="3"><img src="docs/look/test-diary.svg" width="860" alt="The first weeks, day by day: 11 by me, 0 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>🟡👤 <b>THE FIRST TIME IN THE ARENA</b><br>31 October: works, very slow</sub></td><td width="33%" valign="top"><sub>✅👤 <b>THREE MINUTES OF FIGHT</b><br>31 October: at full speed</sub></td><td width="33%" valign="top"><sub>🟡👤 <b>PAST THE CITY ARENA</b><br>2 November: some floor glitches</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>READY-MADE PACKAGE</b><br>0.0.7: the game starts</sub></td><td width="33%" valign="top"><sub>✅👤 <b>UP TO THE PROCESSION</b><br>6 November: video card at 3x</sub></td><td width="33%" valign="top"><sub>✅👤 <b>SHADOWS</b><br>6 November: no dark stripes</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>60 FPS AND VSYNC</b><br>6 November: smooth and sharp</sub></td><td width="33%" valign="top"><sub>✅👤 <b>16:9 WITH MOVIES</b><br>6 November: voices in time</sub></td><td width="33%" valign="top"><sub>✅👤 <b>LONG MOVIES AND KEYS</b><br>9 November: every option of 2.5</sub></td></tr>
<tr><td width="33%" valign="top"><sub>🟡👤 <b>THE 2.5 PACKAGE</b><br>10 November: forest water wrong</sub></td><td width="33%" valign="top"><sub>🟡👤 <b>THE 2.6 PACKAGE</b><br>10 November: water still wrong</sub></td><td></td></tr>
<tr><td colspan="3"><img src="docs/look/test-far.svg" width="860" alt="How each part was first reached: 11 by me, 10 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>FROM START TO TITLE</b><br>Language, movie, title screen</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>EVERY MENU</b><br>New Game, Load, Secrets, Options</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>THE FIRST MATCH</b><br>At full speed</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>SAVE AND LOAD</b><br>Closing the game in between</sub></td><td width="33%" valign="top"><sub>✅👤 <b>CITY ARENA</b><br>Its movies and title card</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>THE ROMAN CAMP</b><br>Chapter 1</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>THE FORUM</b><br>Octavianus, then a street</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>GERMANIAN FOREST</b><br>One freeze, in a long script run</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>THE FORT</b><br>Key, inside, wall and beyond</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>CITY ARENA II AND III</b><br>By script with forced wins</sub></td><td width="33%" valign="top"><sub>✅👤 <b>THE PROCESSION</b><br>Octavianus in front of it</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>THE REST OF THE STORY</b><br>Script: 30 of 31 stages ran</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/test-chapters.svg" width="860" alt="The four chapters, up to 2.9.4: 4 by me, 0 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>CHAPTER 1</b><br>The Wickedness of Men, 2.6 and 2.9.3</sub></td><td width="33%" valign="top"><sub>✅👤 <b>CHAPTER 2</b><br>Baptism by Fire, 2.9.3</sub></td><td width="33%" valign="top"><sub>✅👤 <b>CHAPTER 3</b><br>Wrath of the Gods, 2.9.4</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>CHAPTER 4</b><br>Restoration to Glory, 2.9.4</sub></td><td></td><td></td></tr>
<tr><td colspan="3"><img src="docs/look/test-2-5.svg" width="860" alt="Version 2.5: 19 by me, 1 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>CHANGING KEYS</b><br>Swap two, delete, cancel</sub></td><td width="33%" valign="top"><sub>✅👤 <b>MOUSE BUTTONS</b><br>And the wheel, as keys</sub></td><td width="33%" valign="top"><sub>✅👤 <b>TOGGLE</b><br>One press holds, the next frees</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>MOUSE CAMERA</b><br>Speed, direction, free pointer</sub></td><td width="33%" valign="top"><sub>✅👤 <b>ALT+TAB</b><br>The picture comes back</sub></td><td width="33%" valign="top"><sub>✅👤 <b>MOVIES AT 60</b><br>In time with their sound</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>SKIP MOVIES</b><br>START, every movie</sub></td><td width="33%" valign="top"><sub>✅👤 <b>16:9 AND 21:9</b><br>Menus and scenes</sub></td><td width="33%" valign="top"><sub>✅👤 <b>VIGNETTE OFF</b><br>No grain</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>ANTIALIASING</b><br>FXAA</sub></td><td width="33%" valign="top"><sub>✅👤 <b>6X AND 8X</b><br>The highest resolutions</sub></td><td width="33%" valign="top"><sub>✅👤 <b>VOLUME</b><br>Music and effects</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>UPDATES AND NEW LOOK</b><br>Messages and icon too</sub></td><td width="33%" valign="top"><sub>✅👤 <b>CHEATS</b><br>Every one on the DEBUG page</sub></td><td width="33%" valign="top"><sub>✅👤 <b>FREE CAMERA</b><br>Wireframe and engine panel too</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>TEST PACKAGE</b><br>In an empty folder</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>FIRST SETTINGS</b><br>With no launcher.ini</sub></td><td width="33%" valign="top"><sub>✅👤 <b>THE LOG</b><br>One for each game</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>FINAL PACKAGE</b><br>In an empty folder</sub></td><td width="33%" valign="top"><sub>✅👤 <b>CHAPTER 1</b><br>Up to the Germanian Forest</sub></td><td></td></tr>
<tr><td colspan="3"><img src="docs/look/test-2-6.svg" width="860" alt="Version 2.6: 9 by me, 1 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅🤖 <b>NEW 3D ENGINE</b><br>389,737 programs, no difference</sub></td><td width="33%" valign="top"><sub>✅👤 <b>60 FPS AT 8X</b><br>98 to 99% of pictures on time</sub></td><td width="33%" valign="top"><sub>✅👤 <b>EFFECTS AT THE START</b><br>None made while playing</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>FIELD OF VIEW</b><br>At +30%</sub></td><td width="33%" valign="top"><sub>✅👤 <b>SMOOTH AUDIO</b><br>And the sound in pause</sub></td><td width="33%" valign="top"><sub>✅👤 <b>DIAGONAL RUN</b><br>Better with a controller</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>CROUCHING</b><br>The mouse turns the view</sub></td><td width="33%" valign="top"><sub>✅👤 <b>UPSCALE FIX</b><br>No double outline, 4x and 8x</sub></td><td width="33%" valign="top"><sub>✅👤 <b>CHAPTER 1 TO THE END</b><br>With cheats, highest settings</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>FINAL PACKAGE</b><br>In an empty folder</sub></td><td></td><td></td></tr>
<tr><td colspan="3"><img src="docs/look/test-2-7.svg" width="860" alt="Version 2.7: 2 by me, 0 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>RESHADE</b><br>DirectX 12, presets saved</sub></td><td width="33%" valign="top"><sub>✅👤 <b>SMALLER WRITING</b><br>On the launcher's pages</sub></td><td></td></tr>
<tr><td colspan="3"><img src="docs/look/test-2-8.svg" width="860" alt="Version 2.8: 1 by me, 1 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅🤖 <b>READING THE DISCS</b><br>Russian, European, others refused</sub></td><td width="33%" valign="top"><sub>✅👤 <b>RUSSIAN DISC</b><br>Played for a while</sub></td><td></td></tr>
<tr><td colspan="3"><img src="docs/look/test-2-9.svg" width="860" alt="Versions 2.9 to 2.9.2: 5 by me, 7 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>2.9.2 PACKAGE</b><br>ReShade on and off</sub></td><td width="33%" valign="top"><sub>✅👤 <b>VULKAN, MY FOLDER</b><br>ReShade stays out, as expected</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>VULKAN AND RESHADE</b><br>Off means off</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅🤖 <b>FULL SCREEN</b><br>Saved and kept</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>2.9 PACKAGE</b><br>European disc, empty folder</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>2.9 PACKAGE, RUSSIAN</b><br>It starts in Russian</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅🤖 <b>RESHADE ON AND OFF</b><br>No files left behind</sub></td><td width="33%" valign="top"><sub>✅👤 <b>F1 AND F2</b><br>ReShade's keys</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>BLACK BOX</b><br>25 real pictures</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>TEXTURE PACKS</b><br>Sizes and transparency</sub></td><td width="33%" valign="top"><sub>✅👤 <b>YOUR OWN MOVIE</b><br>One film replaced by an MP4</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>G-SYNC</b><br>On a 180 Hz screen</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/test-2-9-3.svg" width="860" alt="Version 2.9.3: 6 by me, 2 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>CHAPTERS 1 AND 2</b><br>To the end, no problems seen</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>FOREST WATER</b><br>As on the PS2</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>AMERICAN DISC</b><br>First arena, mouse, cheats</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>NO DOUBLE OUTLINE</b><br>UPSCALE FIX, far away too</sub></td><td width="33%" valign="top"><sub>✅👤 <b>SHARPER WATER</b><br>With UPSCALE FIX on</sub></td><td width="33%" valign="top"><sub>✅👤 <b>FPS COUNTER</b><br>Sharp with ReShade on</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/test-2-9-4.svg" width="860" alt="Version 2.9.4: 2 by me, 2 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>THE WHOLE GAME</b><br>Four chapters, European disc</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>EVERY AREA</b><br>Visited by a script</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>5.7 HOURS OF PLAY</b><br>No crash, 95 saves, 97 loads</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>F11 AND ALT+TAB</b><br>During movies and menus</sub></td><td></td><td></td></tr>
<tr><td colspan="3"><img src="docs/look/test-2-9-5.svg" width="860" alt="Version 2.9.5: 11 by me, 5 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>CLEAN</b><br>Forest and river of Chapter 1</sub></td><td width="33%" valign="top"><sub>✅👤 <b>FADES WITH CLEAN</b><br>Between two scenes</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>HD OPENING MOVIE</b><br>With the American disc</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>RESET KEYS</b><br>Back to the starting ones</sub></td><td width="33%" valign="top"><sub>✅👤 <b>RUSSIAN VERSION</b><br>With the changes of 2.9.5</sub></td><td width="33%" valign="top"><sub>✅👤 <b>PS4 CONTROLLER</b><br>Seven buttons changed</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>MINIMIZING, DIRECTX 12</b><br>The picture comes back</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>MINIMIZING, THE OTHERS</b><br>DirectX 11 and Vulkan</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>FIRST START</b><br>In an empty folder</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>DIRECTX 11</b><br>Ten minutes, smooth</sub></td><td width="33%" valign="top"><sub>✅👤 <b>SCREEN WITHOUT G-SYNC</b><br>Smooth, no problems</sub></td><td width="33%" valign="top"><sub>✅👤 <b>50 FPS</b><br>From the game's own menu</sub></td></tr>
<tr><td width="33%" valign="top"><sub>🟡👤 <b>FRAME RATE 50</b><br>Stayed at 60: fixed in 2.9.6</sub></td><td></td><td></td></tr>
<tr><td colspan="3"><img src="docs/look/test-usa.svg" width="860" alt="American disc, up to 2.9.5: 9 by me, 8 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>START TO THE ARENA</b><br>Movies, title, New Game</sub></td><td width="33%" valign="top"><sub>✅👤 <b>FIRST ARENA</b><br>The fights</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>16:9 AND 21:9</b><br>Everything in place</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅🤖 <b>60 FPS</b><br>Steady, no late pictures</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>SOUND</b><br>Listened to: fine</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>FIELD OF VIEW</b><br>And vignette off</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>FREE CAMERA</b><br>F8</sub></td><td width="33%" valign="top"><sub>✅👤 <b>CHEATS</b><br>And the DEBUG page</sub></td><td width="33%" valign="top"><sub>✅👤 <b>MOUSE CAMERA</b><br>Looking around</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>THE RIGHT PROGRAM</b><br>Chosen from the disc</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>HD OPENING MOVIE</b><br>Played to its end</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>TEXTURE PACKS</b><br>Sharper than without</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/test-29-6.svg" width="860" alt="Version 2.9.6: 14 by me, 13 by the AIs"></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>THE WHOLE GAME, EUROPE</b><br>In Italian, to the credits</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>THE WHOLE GAME, AMERICA</b><br>To the credits</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>WIDE: LIFE AND WEAPONS</b><br>And the crowd's gauge, true shape</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>WIDE: TALKS AND PAGES</b><br>Story, chapters, NOW LOADING</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>WIDE: MAPS AND EXTRAS</b><br>Rome, Game Over, mini games</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>LOCK-ON DOT</b><br>And the lines on every hit</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>DARK PLACES</b><br>Rome, the forest, the arenas</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>FREE MOUSE CAMERA</b><br>And from mouse to controller</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>WALLS AND LADDERS</b><br>The mouse camera there</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤🤖 <b>CHARIOT RACE</b><br>View and steering, American disc</sub></td><td width="33%" valign="top"><sub>✅🤖 <b>THE ELEPHANT</b><br>The mouse camera, both discs</sub></td><td width="33%" valign="top"><sub>✅👤🤖 <b>START SCREEN</b><br>And all its settings</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>VULKAN</b><br>The picture after minimizing</sub></td><td width="33%" valign="top"><sub>✅👤 <b>ANY FOLDER</b><br>Accents, Cyrillic, Japanese</sub></td><td width="33%" valign="top"><sub>✅👤 <b>FRAME RATE 50</b><br>On the European disc</sub></td></tr>
<tr><td width="33%" valign="top"><sub>✅👤 <b>REPORT A PROBLEM</b><br>The zip with the logs</sub></td><td width="33%" valign="top"><sub>🟡👤 <b>VIBRATION</b><br>PS4 controller, on a cable</sub></td><td width="33%" valign="top"><sub>🟡🤖 <b>FIVE LANGUAGES</b><br>The screens of the chapters</sub></td></tr>
<tr><td colspan="3"><img src="docs/look/test-todo.svg" width="860" alt="Still to test: 5 left"></td></tr>
<tr><td width="33%" valign="top"><sub>⬜ <b>RUSSIAN VERSION</b><br>With 2.9.6, and to the end</sub></td><td width="33%" valign="top"><sub>⬜ <b>SAVES FROM PCSX2</b><br>Brought into the game</sub></td><td width="33%" valign="top"><sub>⬜ <b>XBOX, SWITCH CONTROLLER</b><br>Mine is a PS4 one</sub></td></tr>
<tr><td width="33%" valign="top"><sub>⬜ <b>OLDER PROCESSORS</b><br>Without AVX2</sub></td><td width="33%" valign="top"><sub>⬜ <b>ANOTHER PC</b><br>I have only one</sub></td><td></td></tr>
</table>

Every test with its full text: [docs/TESTS.md](docs/TESTS.md).

<sub>I played 2.9.6 with the DEBUG cheats on (no damage, all weapons).</sub>

## Known problems

- **Two antivirus programs may complain.** On VirusTotal the zip is clean ([0 of 65](https://www.virustotal.com/gui/file/27a8ede35c279d6c7bf488354307ccd2f1a9700dc6e328f1366fa2f663c0e0ae)), but the two programs alone, [`sor.exe`](https://www.virustotal.com/gui/file/00fa58a71434e784e29d3bd5163223e486707f6caf2ba42219375a78ea163438) and [`sor-usa.exe`](https://www.virustotal.com/gui/file/3f9dc41ecfdb4a99738eda1e659a5fca77c18dc3c9efba01453ebd83100a03a0), are marked by 2 of 67: Malwarebytes and Trapmine. I believe these are false alarms: both names point to an automatic guess, not to a known virus.
- **The torch gives no light** in some dark places.
- **The sky over one courtyard of Chapter 4** shows a seam and stretched clouds if you look up.
- **Short pauses:** a picture can come late at the start of a scene, while the game loads, and rarely in play.
- **A freeze in the Germanian Forest,** seen once in a scripted test after about 95 minutes. Its cause is not known, and it has not happened again.
- **The sound** has not been compared with the console.
- **One PC only:** Windows 11, Intel i5-8600K, NVIDIA GeForce RTX 3070 Ti, keyboard and PS4 controller.

Run into one of these, or something else? Please [report it](../../issues/new/choose).

<p align="center"><img src="docs/look/sec-how.jpg" width="100%" alt="How it is made"></p>

## How it works

<p align="center"><img src="docs/how-it-works.svg" width="100%" alt="How it works: the game's program from your disc is translated once by PS2Recomp into C++ and built for Windows into sor.exe; it reads your .iso while you play, draws with PCSX2's graphics chip and runs the game's own IOP modules"></p>

[PS2Recomp](https://github.com/ran-j/PS2Recomp) rewrites each instruction of the PS2 program as C++. That C++ is built for Windows together with a runtime that plays the part of the rest of the console: memory, disc reader, graphics, sound. **The game's original code runs, translated:** it is not rewritten by hand.

## For developers

| Folder | What is in it |
|---|---|
| `pc/` | Our part of the program, and the build files |
| `sor-gs/` | The video card part: PCSX2's graphics chip in a library of its own ([README](sor-gs/README.md)) |
| `patches/` | Our changes to PS2Recomp and PCSX2, each one explained ([README](patches/README.md)) |
| `strumenti/` | "Tools": Python scripts that read the disc and make the function map |
| `scripts/` | The scripts to build and start the game |
| `thirdparty/PS2Recomp` | PS2Recomp, at the commit we use |

Many names and comments in the code are in Italian.

<details>
<summary><b>Build it yourself</b>, step by step</summary>

You build the game once, on your PC, from your own disc image. It takes some setting up, then one command does the rest. All of this was tested on one PC, with Windows 11 and Ubuntu 26.04.

#### What you need

- Your own image of the disc: Shadow of Rome, PAL, SLES-52950, as an `.iso` file. If you have only the disc, copy it to an `.iso` file first, with a disc copying program on a PC with a DVD drive.
- Windows 10 or 11, 64-bit, with a processor that has SSE4.1 (nearly every PC since about 2009). A processor with 6 cores or more is best: the game needs them to run at full speed.
- About 2 GB of free disk space, and an internet connection during the build (it downloads some code it needs, for example for the movies).
- WSL with Ubuntu: a Linux system inside Windows, made by Microsoft. The build runs there; the game then runs in Windows.

#### Step 1: install the tools (once)

1. Open PowerShell as administrator (right-click the Start button and choose "Terminal (Admin)", or "Windows PowerShell (Admin)" on Windows 10) and run:

   ```
   wsl --install
   ```

   Restart the PC when it asks. Then open **Ubuntu** from the Start menu and choose a user name and a password. More help: [Microsoft's guide](https://learn.microsoft.com/windows/wsl/install).

2. In the Ubuntu window, install Git, CMake, a C++ compiler and Python (it asks for the password you just chose):

   ```bash
   sudo apt update
   sudo apt install build-essential cmake git python3 wget
   ```

3. Still in Ubuntu, download [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases), the compiler that makes the Windows program, and unpack it into a folder called `llvm-mingw` in your home folder. These are the commands for the version I use (20261020, clang 23.1.4):

   ```bash
   cd ~
   wget https://github.com/mstorsjo/llvm-mingw/releases/download/20261020/llvm-mingw-20261020-ucrt-ubuntu-22.04-x86_64.tar.xz
   tar -xf llvm-mingw-20261020-ucrt-ubuntu-22.04-x86_64.tar.xz
   mv llvm-mingw-20261020-ucrt-ubuntu-22.04-x86_64 llvm-mingw
   ```

   If you keep it somewhere else, set the `LLVM_MINGW` variable to its folder.

#### Step 2: download and build the game

Run these in the Ubuntu window.

1. Go to your Windows user folder, so that Windows can start the game from there, and download the project. In Ubuntu, `C:\Users\YOUR_NAME` is written `/mnt/c/Users/YOUR_NAME`:

   ```bash
   cd /mnt/c/Users/YOUR_NAME
   git clone --recurse-submodules https://github.com/Korvonordico/shadow-of-rome-recompiled.git
   cd shadow-of-rome-recompiled
   ```

2. Build everything from your disc image. If it is `C:\Games\game.iso`, write:

   ```bash
   scripts/setup.sh "/mnt/c/Games/game.iso"
   ```

   It takes about a quarter of an hour on a 6-core PC (measured on two early builds). It reads the game's program from your image, translates it and builds `_build/sor.exe`, the European game with its start screen inside. If the build fails, the reason is at the end of `_build.log`.

Nothing it creates is uploaded anywhere or committed to Git: `disco/`, `mappa/`, `analisi/`, `gen/`, `_tools/` and `_build/` stay on your PC. The game's large files are not copied: they are read from your image while you play, so keep the image where it is.

<details>
<summary>What the build does, step by step</summary>

`scripts/setup.sh` patches PS2Recomp and builds its tools, reads the executable and the IOP modules from your image, makes the function map from the executable's own debug information, translates the game to C++, downloads and builds the part of FFmpeg the movies need (in `~/.cache/shadow-of-rome-ffmpeg`), and builds `_build/sor.exe`.

</details>

#### Step 3: the video card part and the pictures

`scripts/setup.sh` builds the game, not the video card part. From the ready-made package copy into `_build`, next to `sor.exe`:

- `sor-gs.dll`, `sor-vu.dll` and all the other DLLs;
- the folders `resources`, `textures`, `gpu-data` and `reshade-shaders`;
- `logo.png`, `start-screen.png`, `ReShade.ini` and `ShadowOfRome.ini`.

To build the DLLs yourself, with Visual Studio, see [sor-gs/README.md](sor-gs/README.md) and `pc/sorvu/build.bat`. Without `sor-gs.dll` the game draws on the processor; without `sor-vu.dll` it uses its own, slower VU1.

#### Step 4: play

Double-click `_build/sor.exe`, choose **INSERT DISC**, pick your `.iso`, then **START**. You can also drag your `.iso` file onto `run.bat`, or write `scripts/run.sh "/mnt/c/Games/game.iso"` in the Ubuntu window: these two skip the start screen.

</details>

**The two discs are two programs.** The two games are not the same program: the American one was built a little differently by Capcom (its code sits at slightly different addresses), so this project translates it separately and moves every fix of the port (widescreen, 60 FPS, camera, cheats, HD movies, vignette) to the American addresses with a tool (`strumenti/rimappa_usa.py`). A fix that would point to an address that has no American match does not build, instead of doing something wrong.

<details>
<summary><b>How the hardest bugs were found</b>, and the tools made for them</summary>

Added for the menu work, because that is what the problems needed:

- scripted key presses timed from a point in the game, plus contact sheets of screenshots (`strumenti/mosaico.py`) that Claude reads to see each screen: every menu result above was checked on a picture;
- a script that plays by itself, with key presses, reading positions and life from the game's memory: this is how the First Match was played to its end;
- a small script that sends real key presses to the window with Windows' `SendInput` (`strumenti/tasti_veri.py`);
- logging wrapped around single functions of the running game, to follow a wrong value back to its cause.

An example of this debugging: a volume of 10 was invisible in the Options menu. Claude followed it through the number printing and the game's software floating-point code, down to a translated branch that looked at only 32 bits of a 64-bit register. That happened in an unattended session; my part was the plan for this stage and the rule that a result counts only when it has been checked directly.

Added for the first arena:

- a copy of the game's whole memory taken at a chosen function call, and watches on single memory words that report which call changed them;
- dumps of what the game sends to the PS2's vector unit, and a small disassembler for its microcode (`strumenti/vudis.py`);
- the original machine code of a function, read from the game's executable and compared with what PS2Recomp's replacement does.

Another example: the screen went black after the difficulty choice, and the first clue pointed at the game's timer code. That was only the victim. Following the memory watches back showed the movie's video data overflowing its buffer and overwriting the player's model, because PS2Recomp ran the movie callbacks later instead of during the call. Reading the broken model then corrupted the rest of the memory. After that fix, the 3D took four more separate fixes. One of them: in the character microcode, bone weights were 8 times too small, and that was found by reading the microcode itself.

Added for the speed and the sound:

- a test remote control inside the program (`pc/sor_prove.cpp`): keys injected at the point where the program reads the keyboard, without touching the real one, plus screenshots, a sampling profile and per-thread timings on command;
- a list of every drawing pass of one frame (`SOR_GSDUMP`), and one number that measures how wrong a screenshot is, so that many tries can be compared without looking at each picture;
- a comparison of the new fast drawing code with the original, primitive by primitive (`SOR_GSCONFRONTO`), and with the VU1 interpreter (`SOR_VU1VERIFICA`);
- a recording of the sound output to a file (`SOR_AUDIO_PCM`), read as numbers: nobody can listen from inside a script.

Another example: after the drawing moved to several threads, part of the first 3D scene turned blue and green. It looked like a race between threads, but it stayed the same with one thread. Trying which group of passes fixed the picture showed that one pass read a page and the next one wrote it: the check looked only at the opposite order (read after write). The threads take the screen in bands, so a band further down could read what a band above had just overwritten.

Added for the speed of the first arena:

- a cost table of the drawing by kind of primitive and by segment (`SOR_GSCLASSI`), and a run with no pixels drawn at all (`SOR_GSSENZADISEGNO`), which showed that the drawing was the real limit and not the game's thread;
- the same screenshots taken with the published build and the new one, in the same scene, compared number by number;
- a trap on one page of the game's memory (`SOR_TRAPPOLA`) that reports which code writes to it;
- a profile-guided build, tried and dropped: it gained about 5%, not worth the complication.

Another example: a change that made the drawing faster also put a light veil over the picture, in 63% of the pixels. It was faint, and the comparison with the published build is what showed it. It stayed the same with one thread, so it was not a race. Trying the image uploads in groups led to two of them, which had been separating drawing passes by accident: the game writes the same memory as 16-bit colour and then as depth, and in those two formats the same memory lands on different screen lines, so the two passes fell into different bands and lost their order. The fix checks for exactly that case. The picture now matches the published build, apart from 0.005% of the pixels.

Added for the saves and the controls:

- commands in the test remote control that read and write the game's memory while it runs (`=peek`, `=poke`): one of them forces a win, so the save screen can be reached without playing a whole round, and it is written down in "The first tests in detail" that the win was forced;
- reading the camera's position from the game's memory while it runs, to measure when and how far it jumps.

Another example: in the fights the camera kept jumping in close behind Agrippa's shoulder, and it looked like a fault in the controls. The measurements showed the camera moving about 400 units away from where it should be in a quarter of a second. Reading the code that runs in that room led to one instruction, the square root: PS2Recomp took its value from the wrong register, so every distance computed that way was wrong. The instruction appears 182 times in the game, and a small script confirmed that the register PS2Recomp was reading is the unused one in all 182.

Added for the music (temporary code, not kept in the repository):

- a report, once per second, of the IOP's threads with the cycles each one used, how often each semaphore was signalled, and the state of the game's music stream in the IOP's memory;
- a trap on single words of the IOP's memory, reporting the code that writes to them.

Another example: the title screen had no music. Reading the game's code suggested a problem in the music stream, and that was only the victim. The report showed one sound thread using 100% of the IOP's time, so the music thread never got a turn. That thread was spinning because its semaphore number had been overwritten, and the trap showed who did it: a copy in the sound driver. PS2Recomp counted the size of that copy (`_wmemcopy`) in words, while the driver passes bytes, so it copied 4 times too much. After that the music was still silent, for a second reason: the input volume 0x7FFF was doubled and became -2.

Added for the movies and the freeze after the First Match:

- the trap on a memory word now reports only the code that really changes that word (`SOR_TRAPPOLA`), and the test remote control can also read the IOP's memory (`=ipeek`).

Another example: the movie's picture was black, with only its subtitles and one small square in a corner. The decoding was fine: the frames were real. The game builds a list of one upload per 16x16 block, and only the first one reached the graphics chip. The size in the list's first tag was double the right one, because one of PS2Recomp's replacements for a library function also updated it, on top of the game's own translated code. The DMA chain then read image commands as if they were its next tag, and stopped.

Added for the grey shape on the floor (0.0.6):

- a command in the test remote control (`gstutti`) that writes every drawing primitive of 4 frames to a file, including the triangles the vector unit throws away, so that a missing piece of floor can be followed back to the code that dropped it.

Another example: the grey shape on the sand looked like a drawing difference, to be left for later. Writing out every primitive, the thrown-away ones too, showed it was a hole instead: the triangles of the floor near the camera were thrown away, because they reach behind the camera. The game has a separate way to draw those, and it chooses it from a flag of the vector unit that no translated instruction wrote. Setting that flag made the floor appear, and dropped the game to 4 frames per second, because the separate way uses jumps the fast vector unit code could not follow yet. Teaching it those jumps brought the speed back.

Added for the video card (1.9):

- a copy of everything the game sends to the graphics chip, handed to PCSX2's graphics chip in a library of its own (`sor-gs/`), with pictures saved every so many frames, so that the two drawings can be compared on the same moment;
- a report, every 250 pictures, of how long each picture stayed on screen and of every long pause, saying whether the game handed the picture late or the video card drew it slowly (`SORGS_PACING`).

Another example: long dark stripes joined the characters on the floor, and they looked like a fault of the new drawing. They were the same with the processor drawing, so the fault was in what the game sends. Writing out every drawing primitive showed the shadows' corners shifted by two places: the game sends its shadows with `sceDmaSendI`, which copies some words and skips others (interleave mode), and PS2Recomp copied them all.

Another example: at 60 frames per second there were short pauses. A first cause, found in the tests, which run with the window hidden, was Windows 11 itself: it slows down the timers of a program whose window is hidden or covered, so the game's clock woke up as much as 15 milliseconds late. The game now asks Windows not to slow it down. The rest came from the screen: at 180 Hz each picture should stay on screen for 3 refreshes, and only about half of them did; the others stayed 2 or 4. VSYNC now keeps them even.

</details>

<details>
<summary><b>The first tests in detail</b> (up to 0.0.7)</summary>

The details below were written up to 0.0.7, when the processor drew the picture. The video card changes how the picture is drawn, not the game's logic.

**What works**

- The whole executable is translated to C++ and built for Windows, with no errors.
- All the game's original IOP modules load and run in PS2Recomp's IOP simulator (the IOP is the PS2's second processor: it runs the sound, the disc and the memory cards).
- From the start to the menu, on screen: the language choice, Start Game and Change video mode (with the NTSC test), the memory card check, the violence warning, the CAPCOM logo, the title screen and the main menu.
- Every menu, opened and closed, checked on pictures:

| Menu | Works | Notes |
|---|:---:|---|
| New Game | ✅ Up to the first arena | See below |
| Load Game | ✅ | It finds a game saved after City Arena Round I and loads it. With no game saved it says "No data present": the file made at startup is not a game in progress |
| Secrets of Rome | ✅ | Cheats and the Salvo Master List with its pages open and close. The other 6 entries are locked, as on a new game |
| Options: Subtitles / Tutorial, Sound, Controller, Violence | ✅ | Each value changed and put back |
| Options: Screen | ✅ | Brightness and Screen Position pages |
| Options: Control Explanation | ✅ | All 3 pages |
| Options: Default, OK | ✅ | Default puts the changed values back |

- **The first arena, in 3D:** after New Game and the difficulty choice come the trainer's briefing, the "First Match" map, the controls page, then Agrippa at the gate of the City Arena. Checked on pictures, with scripted keys.
- **Saving and loading:** the game saves after the First Match ("First Battle - Fini", see below) and offers to save after City Arena Round I. Tested on City Arena Round I: "Save Successful", the game closed and opened again, Load Game finds "City Arena Round I", "Load Successful", and the game goes on from City Arena Round II. **The win was forced by writing to the game's memory in the test:** nobody has won that round by playing yet. Starting from an empty memory card also works, both when you create the save file at the start and when you skip it and save later (that second way was followed up to the last confirmation). The saves are in the `mc0` folder, next to `sor.exe`.
- **The 60 Hz choice is remembered:** after you choose it in Change video mode and press Start Game, the game writes `settings.ini` next to `sor.exe`, and the next start begins in that mode. See [Settings](#settings). Tested with scripted keys, not yet from the launcher.
- The keyboard, with real key presses sent to the window by a script (Enter, the down, left and right arrows, Space, X, V). The arrow keys and W A S D move the left stick, and with them Agrippa walks in the first arena (checked with keys injected inside the program, not on a real keyboard).
- **Speed at 50 Hz, the game's PAL mode (the European version):** full speed from the menu to the fight, in a window, on the test PC with nothing else running. Measured in vblanks per second, which here means frames per second: 50 is full speed. The earlier build is on the same PC:

| Part | Earlier build | Now | Lowest second now | Full speed now |
|---|---|---|---|:---:|
| Menu | 50 | 50 | 49.9 | ✅ |
| Trainer's briefing | 43 | 50 | 42.6 (one second, once) | ✅ |
| First room | 41.8 | 50 | 49.7 | ✅ |
| Arena | 36.9 | 49.9 | 49.8 | ✅ |
| Fight | 37 | 50 | 49.9 | ✅ |

- **The sound:** I listened to it by hand on an older build: it sounds fairly good. The sound mix has changed since (see the reverb below) and has not been listened to again.
- **The music:** the title screen, the menu and the arena have their music. Checked as numbers on a recording of the output, not by ear: the level goes from silence to about 3000-4000 RMS on the title screen and in the menu, with no clipping. In 30 seconds of title music, the short holes of exact silence went from 155 to 0.
- **The movies:** the opening movie plays with its subtitles and sound, 30 pictures per second at 50 Hz and at 60 Hz, and goes on to the title screen at its end. Start skips it (since 2.5, every movie). The title screen's attract movie and the movie after New Game play too. Checked on pictures and as numbers on a recording of the output (all 178 seconds of sound, with no holes in a 60-second sample), not by ear. They are decoded with a small part of [FFmpeg](https://ffmpeg.org), and the picture reaches the screen as a texture, as in the original game. From the second movie on, the sound used to break and the screen stayed grey with a beep after the "City Arena" title card: fixed on 2 November (patch `0016`), and tested by hand.
- **The First Match, played to its end:** this win was not forced. A test script (not published) reads positions and life from the game's memory and presses the keys: it walks to the enemies, hits them, closes the tutorial pages and opens the doors with ○. All the waves die, including the last opponent (2816 life), and the game does the rest by itself: result screen, save, "Chapter 1: The Wickedness of Men", and the next stage, a Roman camp in a forest (area 050). Load Game then finds the save as "First Battle - Fini" and goes on to Chapter 1, even after closing the game. **The script had help:** it refilled Agrippa's life 18 times when it fell below 500 of 2048, because it fights badly and never guards. So nobody has won this fight without help yet. Without the refill, in one attempt Agrippa died with 1 enemy of the first group left, and in another he had 39 life left when that group was dead. The Game Over works: blood runs down the screen and Continue goes back to the waiting room. Over that whole session the median was 50 frames per second, and 5% of the seconds, loading included, were below 33 (not looked into).
- **The forest stage, played to its end, and what comes after:** this was not forced either, and the same script played it, with the same kind of help (Agrippa's life refilled once). The stage asks you to climb the hill at the far end of the camp, talk twice to the soldier by the fence, and choose "Inform the men that we are moving out." in his menu. If you press ✕ without moving down, the menu answers "Nothing, yet." and nothing happens. Then enemies appear; when they are dead, the game goes by itself to the Forum in Rome, with Octavianus, then to a street leading to the Senate House, then to the Germanian Forest with Agrippa. That is the order the game's own story follows. The tests skipped movies, so the Senate House was not seen: it may be a movie. The Germanian Forest has not been finished: the script fought through part of it and climbed a ladder (ladders work), then **the game froze**, with the same picture staying on the screen and the game's logic stopped. Something had written drawing data over most of the game's memory, starting at address 0x4000; the cause has not been found, and it has happened once, after about 95 minutes of play. Later tests did not freeze: about 30 minutes from a forced jump to the upper walkway, 46 minutes of fighting in the stage, and 108 minutes in the stage (the script fought for the first 15 minutes or so, then walked back and forth; median 49.9 frames per second, 0.5% of the seconds below 40). From the walkway ○ on a door leads to the next area (052), where the script killed the enemy and picked up the "Germanic Tribe Fort Key". With that key, ○ opens the fort's door and the game goes by itself to the inside of the fort (area 053), reached only this way so far. The picture in the forests is very dark: it has not been compared with the original.
- **The fort (areas 053 to 056), reached by a forced jump to 053:** in 053 the script killed two enemies, then two more came, and when they were dead the game went by itself to the next area (054), the fort wall. There the enemies on the ground die, but ○ does not open the big door: two archers stand on the wall, and the script cannot reach them. Moving Agrippa next to them by writing to the game's memory did not settle it: next to the first archer, that archer left the game's list of enemies; next to the second one, the move did not hold; walking on the wall with no life refill, Agrippa died, and Continue went back to area 050. The next two areas, 055 (behind that door, 12 enemies: the script killed none of them in 4.5 minutes) and 056, were reached only by forced jumps: they load and run, and the screenshots of 054 and 055 look right. Speed, one run each: a median of 49.9 frames per second in 053 to 056, with 1.6 to 2.3% of the seconds below 40. So 053 to 054 has been played by a script, the rest has not been played.
- **The next arena, reached with one forced ending:** a different test forced only the end of the forest stage. The game then goes by itself to the waiting room, with a dialogue with the trainer, and after the script talks to the people there it goes on to the next arena (area 072), with 9 opponents and 4 statues. The script finished this fight with the same help (life refilled 24 times), and the game went back to the waiting room by itself. The story does not go there after the forest when played, so this only shows that the fight works. It is slow: a median of 32 frames per second in an earlier test, and 5% of the seconds below 20.
- **After the first arena:** with each win forced by writing to the game's memory (nobody has won these by playing), City Arena Rounds II and III and the first stage with Octavianus load and run at full speed, the game saves after each of them, and Octavianus walks with scripted keys. A forced win alone does not end the Octavianus stage: it asks to save and starts the stage again, because the game also needs to know which story point comes next (see below).
- **Later parts of the game, reached by jumping:** nobody has played this far. A test script writes to the game's memory to change area, the same way the game does it, without following the story. Of the first 93 areas tried, most load and show the place, including the chariot race, the forest camp and later arena fights, usually at or near full speed (9 were below 40 frames per second when measured). 10 stop on "Now Loading", 3 could not be entered, and in 1 the game closed by itself. A later round of 145 areas, after the 0.0.6 fix, stopped in the same places, except that one more area can now be entered and two no longer close the game. It is not known yet whether these are real bugs or come from the jump, which does not change the playable character. Water surfaces used to break the picture and slow the game to a few frames per second: that is fixed.
- **The story order, walked with forced endings:** nobody has played this far either. The game keeps a table of its story points, in order. A test script writes a point's number to the game's memory and forces the end of the stage, and from there the game does the rest by itself: result screen, save, the next area. The script also writes which character should be used next. 31 points were tried, from the first Octavianus stage to area 0c0. 30 of them reach their area and keep running, and the pictures checked show real dialogues, story pages and the right character. Most ran at 40-50 frames per second; the slowest measured were 24, 35 and 39, each measured once. One point (area 031, scene 14) stops while loading every time, even from a fresh start: it is not known yet whether that comes from the forced ending. Two points (the last ones in area 082) moved on to area 061 by themselves a few seconds later, and it is not known why. Stages were entered, not played, so this does not show that each one can be finished. Area 081 stopped on "Now Loading" when jumped to, but loads this way, so that stop seems to have come from the jump.
- **Long sessions:** the game could close by itself ("EE invocation stack space exhausted") after many area changes in one session. Each game thread that needed one got a small block of memory, there is room for only 64, and they were never given back. They are now reused when a thread is deleted: in two test sessions, 30 and 26 blocks were asked for and only 4 had to be new each time. Neither session asked for more than 64, so a very long session has not been tested on this.
- **The grey shape near the camera (fixed in 0.0.6):** with the fix, in the same scripted arena tests the shape is gone, and in one frame the sand went from 107 to 479 triangles. Speed, one run each: 47.9 frames per second instead of 48.4 on a walk with scripted keys, 44.3 instead of 45.5 in a scripted fight (the two fights were not identical).

**What does not work, or is not checked**

- **60 frames per second with the processor drawing is not steady.** (The video card, in 1.9, holds 60.) The game's own 60 Hz mode (Change video mode, the NTSC test) can be chosen and works. Two runs on the test PC: menu 60 and 60, trainer's briefing 59.9 and 57.9, first room 59 and 58, arena 43.9 and 50.9, fight 51.9 and 54.9. With the drawing switched off, every part holds about 60, so the drawing is what is missing: it runs on the processor and fills about 15 screens of pixels per frame. Steady 60 needed the drawing moved to the video card: that is 1.9.
- **Speed needs the cores:** in the arena the drawing threads use 70-87% of their cores at 50 Hz. If other programs keep the processor busy, it will slow down. It has been measured on one PC only.
- **The camera:** it no longer jumps in close behind the shoulder, and the first scene, the first room and the arena now show the wider view. The cause was a wrong square root in PS2Recomp (see `0010` in [patches/README.md](patches/README.md)). The same scripted test, pressing ✕ in the first room: before, the camera moved from distance 101 to 526; now from 94 to 121. A second fix (`0011`, float to integer conversion that rounded instead of truncating) removed the bars that stood in front of the view in the arena. With both fixes, short drops appear in the first room and on the way to the arena (35 to 39 frames per second for 1 to 6 seconds): the cause has not been looked for. Tested with scripted keys and compared with the old build on screenshots, not against the original game on a PS2. The same fix changes every distance the game computes this way, so enemies may behave differently too: this has not been checked one by one.
- **Fighting is checked by a script, not by a skilled player:** a test script steers Agrippa with key presses and fights the whole First Match. Agrippa's life bar goes down when he is hit, enemies lose life and die, and weapons and shields can be picked up (seen on pictures and in the game's memory). Whether the fights feel right, and whether the timing is fair, can only be judged by someone playing. After the First Match the game used to freeze sometimes while loading the next round: garbage read as a position by the lock-on code made the wall check write outside its grid. That is fixed (see `0013` in [patches/README.md](patches/README.md)).
- **Reverb is written but not heard:** the game's own sound driver runs in the IOP simulator and drives a simulated SPU2 sound chip (48 voices, envelopes, DMA, streaming, reverb). In the first arena the game keeps the reverb's output volume at 0, so it changes nothing there. Forcing that volume in a test: no clipping and nothing runs away, and the sounds of the fight get up to about 15% stronger. Nobody has listened to it yet, and the zones where the game turns it on have not been reached.
- **A small difference left in the picture:** drawing on several threads and drawing strictly in order differ slightly (0.85% of the pixels by more than 16 out of 255, in the trainer's briefing). It has not been explained yet.

</details>

## Made with AI

I am not a programmer by trade. I play, find what is wrong, decide what changes and what gets published. Three AIs do the technical work, and a result counts only when it has been checked on the real game.

<table>
<tr>
<td align="center" valign="top" width="50%"><b>1. I PLAY</b><br><sub>I find what is wrong<br>and say how it should be</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><b>2. THE AIs WORK</b><br><sub>Each one on its own piece,<br>in its own copy</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
<tr>
<td align="center" valign="top" width="50%"><b>3. OLD VS NEW</b><br><sub>The same moves in both versions,<br>pictures side by side</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><b>4. I PLAY AGAIN</b><br><sub>It stays only if<br>it is really better</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
</table>

| Who | What they did |
|---|---|
| **Claude** (Anthropic) | Since the first version: most of the code, the scripts and the patches, and the final check of the others' work |
| **GPT** (OpenAI) | Since 2.9.6: the lock-on dot, parts of the mouse camera, the light in dark places, new letters in place of the last ones from 2005 |
| **Gemini** (Google) | Since 2.9.6: test runs, reviews, research, and reading the screens in five languages |

### My workstation

One PC at home (Intel i5-8600K, NVIDIA RTX 3070 Ti, 32 GB, Windows 11) and a set of tools around it, some mine and many by others. These are the ones used for this port.

**Where the AIs work**

| | What it does here |
|---|---|
| [Hermes](https://github.com/NousResearch/hermes-agent) | The agent platform where Claude and GPT work, set up with my own rules, notes and instructions for each kind of job. One is about PS2 ports: it started from my earlier attempts and grows with every mistake |
| [Claude Code](https://claude.com/product/claude-code) | Runs the long jobs that go on by themselves, in installments |
| [Antigravity](https://antigravity.google) | Where Gemini works, in its own copy of the game |

**My own tools**

| | What it does here |
|---|---|
| [Quotient](https://github.com/Korvonordico/quotient-claude-tokens) | Estimates what a job will cost before it starts and splits the long ones: reaching the main menu took 4 planned sessions |
| [Iris Insight](https://github.com/Korvonordico/iris-insight) | The black box: when the picture freezes, turns black or slows down, it saves the last seconds and a short report. It is in the game too, on F9 ([`pc/blackbox`](pc/blackbox)) |
| Screen reader <sub>(not public)</sub> | Reads the text of a window on my screen, so an AI can check what is really there |
| PS2 library <sub>(not public)</sub> | A search over PS2 and recompilation documents that works on my PC, with [BGE-M3](https://huggingface.co/BAAI/bge-m3) |
| Web guard and permissions <sub>(not public)</sub> | Text from the web is treated as information, never as an order. Publishing, paying and passwords always wait for my yes |

Quotient and Iris Insight are part of [Fake AGI](https://github.com/Korvonordico/fake-agi), the set of tools I am building.

**Made for this port**

| | What it does here |
|---|---|
| Remote control ([`sor_prove.cpp`](pc/sor_prove.cpp)) | Plays hidden copies of the game: presses keys, takes pictures, reads the game's memory |
| Sentinel ([`sentinel.h`](pc/blackbox/sentinel.h)) | Looks at every frame for black screens, frozen pictures, flicker and flashes of wrong colours |
| Skeleton check ([`sor_scheletro.cpp`](pc/sor_scheletro.cpp)) | Checks the bones of every character while the game runs |
| Stress test | Hidden copies with different settings, played by programs: 30 runs and about 23 hours in two days, on both discs. The game stopped five times, four on the American disc and one on the European, always after a forced jump to another area, which a player cannot do: one cause found and fixed, one traced to the jump itself (it landed in a scene that area does not have), the other three still to be understood |
| Old against new | The same moves in the last release and in the new build, then the pictures side by side ([`mosaico.py`](strumenti/mosaico.py) makes the sheets) |
| Disc readers ([`strumenti/`](strumenti)) | Read the game's program, its function names and the vector unit's code, and carry every address over to the American disc |

**Tools by others**

| | What it does here |
|---|---|
| [PS2Recomp](https://github.com/ran-j/PS2Recomp) | Translates the game's program to C++. 24 patches of ours on top ([what each one does](patches/README.md)) |
| [PCSX2](https://github.com/PCSX2/pcsx2) | Its graphics chip draws the picture; the emulator itself is the reference for how the original looks |
| [WSL](https://learn.microsoft.com/windows/wsl/), [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), [CMake](https://cmake.org) | Build the game for Windows |
| [Python](https://www.python.org), [Pillow](https://python-pillow.github.io), [FFmpeg](https://ffmpeg.org) | The scripts, the test pictures and the movies |
| [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN), [Photopea](https://www.photopea.com), [Poly Haven](https://polyhaven.com) | Sharper pictures, retouching by hand, photographs for the skies |
| [Blender](https://www.blender.org) | To check the characters and the arenas taken from the disc |
| [ReShade](https://reshade.me) | The optional colours and filters |

**How much is behind it:** about 25,000 lines of our own code in [`pc/`](pc), without the translated game and other people's code, and more than 2,700 lines of work notes, from the first menu on 30 October 2026 to this version. The full thanks are [below](#credits-and-thanks).

## Credits and thanks

<table>
<tr>
<td align="center" valign="top" width="50%"><b><a href="https://github.com/n0l4n666">@n0l4n666</a></b><br><sub>The first player to send reports:<br>movies, sound, antialiasing</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><b><a href="https://github.com/Gabominated">Gabominated</a></b><br><sub>The idea behind CLEAN,<br>used with permission</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
<tr>
<td align="center" valign="top" width="50%"><b><a href="https://github.com/Luger-git">@Luger-git</a></b><br><sub>The Russian version,<br>and the full screen fix</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
<td align="center" valign="top" width="50%"><b><a href="https://playported.com/ports/1643-shadow-of-rome/">PlayPorted</a></b><br><sub>Lists this port<br>on its site</sub><br><img src="docs/look/line.svg" width="440" height="3" alt=""></td>
</tr>
</table>

**What this port is built on**

- [ran-j/PS2Recomp](https://github.com/ran-j/PS2Recomp), the recompiler and runtime this port is built on. We use upstream commit `e5636981` directly, with our patches, and no fork of it.
- [PCSX2](https://github.com/PCSX2/pcsx2) (GPL-3.0), the PS2 emulator. Its graphics chip draws the picture on the video card (`sor-gs.dll`, built from its source), with its fixes for this game from its GameIndex. The reverb follows its `SPU2/Reverb.cpp` and `SPU2/ReverbResample.cpp`, including the filter tables.
- [drakolordx7/KillzoneRecomp](https://github.com/drakolordx7/KillzoneRecomp) (GPL-3.0): its kzvu library (`ext/kzvu`) packs PCSX2's VU1 recompiler, microVU, for a recompiled game. This port's copy is in `pc/kzvu`, and `sor-vu.dll` is built from it (`pc/sorvu`).
- [TekRantGaming/cartoon-network-racing-recompiled](https://github.com/TekRantGaming/cartoon-network-racing-recompiled) (GPL-3.0), the Cartoon Network Racing port: `pc/sor_vu1.cpp`, which connects the game to `sor-vu.dll`, is adapted from its `cnr_vu.cpp` and from KillzoneRecomp's `kz_vu.cpp`.
- [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) by Xintao Wang (BSD-3-Clause): the small network that makes the menus and the HUD of your own disc sharper, at the first START.
- [Poly Haven](https://polyhaven.com) (CC0): the photographs behind the new skies, by Greg Zaal, Jarod Guest, Sergej Majboroda, Sergey Rudavin and Dimitrios Savva.
- Cinzel, Philosopher, Cardo and Carlito (SIL OFL 1.1): the fonts of the new letters.

<details>
<summary><b>All the other tools and libraries</b></summary>

- [victor-takai/rogue-galaxy-recomp](https://github.com/victor-takai/rogue-galaxy-recomp), used as a reference for how to organize the project and for how to use PS2Recomp. It is built on [Sinan Karakaya's fork](https://github.com/Sinan-Karakaya/PS2Recomp) of PS2Recomp.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) by Martin Storsjö, the compiler used to build for Windows.
- [FFmpeg](https://ffmpeg.org) (LGPL), the MPEG-2 decoder for the movies. It is downloaded and built by `pc/compila_ffmpeg.sh`: no part of it is in this repository.
- [SoundTouch](https://www.surina.net/soundtouch/) by Olli Parviainen (LGPL-2.1), the library PCSX2 uses too: SMOOTH AUDIO stretches the sound with it when the game slows down. How much to stretch follows PCSX2's `Host/AudioStream.cpp`. Its source is in `pc/soundtouch`.
- [ReShade](https://reshade.me) by crosire (BSD-3-Clause) and [SweetFX](https://github.com/CeeJayDK/SweetFX) by CeeJay.dk (MIT): the colours and filters of MODS > RESHADE.
- [Dear ImGui](https://github.com/ocornut/imgui) and [rlImGui](https://github.com/raylib-extras/rlImGui), for the engine panel (F12).
- [pcsx2_cheats_collection](https://github.com/xs1l3n7x/pcsx2_cheats_collection) by xs1l3n7x: its codes for the American disc showed where to look for MONEY, UNLOCK ALL and NO FILMS in the European one.
- [pcsx2_patches](https://github.com/PCSX2/pcsx2_patches): the widescreen patch for this disc by sergx12, whose values the wide camera uses, and the No-Interlacing patch.
- Disable Post-Processing Effects patch idea by [Gabominated](https://github.com/Gabominated/PCSX2), used with permission ([Gabominated/PCSX2#36](https://github.com/Gabominated/PCSX2/issues/36)): GRAPHICS > POST EFFECTS on CLEAN does what that PCSX2 patch does, but keeps the water, the fades and the dim fog of forests, rivers and caves (without it they turn almost black).
- The libraries in the ready-made package, each under its own licence (in its `licenses` folder): SDL3, FreeType, libpng, zlib, Zstandard, LZ4, libwebp, libjpeg-turbo, PlutoSVG and PlutoVG, rapidyaml, the DirectX Shader Compiler, shaderc, and raylib, SoundTouch, Dear ImGui and rlImGui in `sor.exe`. Its fonts are Roboto, Roboto Mono, Cinzel, Font Awesome Free, Twemoji and PromptFont.

</details>

## License

GPL-3.0, the same as PS2Recomp and PCSX2, which the built program uses. See [LICENSE](LICENSE). The libraries in the ready-made package keep their own licences, in its `licenses` folder.

Shadow of Rome belongs to Capcom. The logo is the official Capcom logo, from the copy uploaded to [SteamGridDB](https://www.steamgriddb.com/logo/17719) by [DARTH-HMD](https://www.steamgriddb.com/profile/76561198842967508), with "Recompiled" added. If Capcom asks, it will be removed. The icon of the program and of its window is a gold aureus of the emperor Nerva: photo by the [American Numismatic Society](http://numismatics.org/collection/1958.214.7), released as public domain (CC0) on [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Gold_Aureus_of_Nerva_(MANTIS).jpg), cut round. This project is not connected to Capcom or Sony.

---

If you'd like to support me, have a look at my other projects on my profile: [github.com/Korvonordico](https://github.com/Korvonordico).
