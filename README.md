<p align="center">
  <img src="https://m.gjcdn.net/game-thumbnail/500/1125958-cywqz5r8-v4.webp" width="500">
</p>

# FiveNightsatFreddys-PSP
![C++20](https://img.shields.io/badge/C%2B%2B-20-saddlebrown)
![Platform](https://img.shields.io/badge/Platform-PSP-purple)
![Status](https://img.shields.io/badge/Type-Homebrew-yellow)
![Price](https://img.shields.io/badge/Price-Free-darkred)

~Welcome to your new summer job at Freddy Fazbear's Pizza, where kids and parents alike come for entertainment and food as far as the eye can see!

This page contains a port of Five Nights at Freddy's to the Sony PlayStation®Portable™ (PSP). It runs on almost every PSP™ model - only on 2000, 3000, GO and Street with 64MB of RAM! This port runs on a PSP FAT with 32 MB of RAM, but some textures are missing due to insufficient free memory and the game can crashes randomly.

## About the port
FNaF is a game by Scott Cawthon, originally the port was created by BasDEV/FreDEV and is heavily rewritten and modified by me, CODINGBOT_STUDIO!
The gameplay, mechanics, content, graphics, and sound are the same as in the original FNaF on Steam version v 1.132!

The port is not just a straight decompilation, this project is a heavily rewritten and substantially re-engineered continuation of that work, with a new C++20 implementation of the game's systems, and then **audited event-by-event against the original Clickteam Fusion 2.5 event sheet**. That means the AI timers, the per-night animatronic level tables, the camera priority rules, easter eggs, and much more... all of it follows the original logic, down to quirks like the AI stalls on cameras and the Golden Freddy spawn roll. The current implementation has been extensively reworked, including its audio engine, memory management, threading, rendering pipeline, state machine and gameplay logic.

*"Audio does not go through any library"*
A hand-written mixer (`source/mixer.cpp`) mixes up to 32 voices in software on its own thread, integer fixed-point resampling from 11025 Hz up to 44100 Hz, 8/16-bit mono/stereo sources, looping, pause and streaming, all from one packed archive. Short sounds live entirely in RAM; longer ambience and music **stream from disk in 8K-frame chunks**, so a full night of audio costs almost no memory. Samples are stored in a custom `FPK2` archive (see `tools/pack_audio.py`), a flat header + directory + raw PCM layout that loads in a single pass, no codec overhead at runtime.

*"32 MB models are detected and supported"*
At boot the game probes the heap with real `malloc()` calls, measures what's actually free, and picks the right audio archive: `audio.bin` on 64 MB models or the half-rate `audio_fat.bin` on a PSP-1000. Same code path, same game, just a different sample rate budget.

*"CPU is split into dedicated threads, each with its own priority"*
The game loop runs on its own thread at priority `0x11`, the audio mixer at `0x10` (a missed mix is heard instantly, so it gets near-RT priority), and camera texture reloads on a background thread at `0x30` so the GPU-facing render path only ever draws what it's given and never stalls on asset decoding. Camera PNGs are decoded, swizzled into VRAM and cached on demand; the night loading screen even pre-decodes a few per frame so the first camera open doesn't hitch.

*"Camera textures stream in, not all at once"*
All 11 camera feeds plus their right-side variants are PNGs that get decoded lazily per camera visit and kept in a small cache. `swizzleToVRam` controls whether decoded bitmaps land in system RAM or straight into video memory depending on the context.

*"Saves are plain text"*
Progress lives in `saves/freddy.txt`, one key per line, written through a `.tmp` file and renamed on success so a crash mid-save can't corrupt it. Open it in any editor to see or tweak what's inside; the parser ignores anything it doesn't recognise, so hand-edits are safe: night progress, mode unlocks, stars, all of it.

*"The code is built lean"*
Written in modern C++20, compiled with `-fno-exceptions` and `-fno-rtti` to keep the binary lightweight and minimize runtime overhead. Static allocation is preferred wherever possible to reduce dynamic memory usage and improve predictability. Graphics and rendering are powered by the latest version of OSLib MODv2, providing a dedicated 2D graphics layer tailored specifically for the PlayStation®Portable, on top of raw `sceGu` display lists and a hand-rolled framebuffer setup.

*"A real state machine, not spaghetti"*
Every screen (warning, menu, newspaper, night info, night load, office, custom night, 6AM, power out, jumpscare, game over, endings) is an explicit state in `state::Id` with its own handler. Transitions are deliberate function calls (`initNightinfo()`, `initOffice()`...), which keeps the whole flow readable and makes adding screens (like the pause menu or the rare-screen easter egg) trivial.

## Screenshots
<table>
  <tr>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/menu-updated_orig.png" width="500"></td>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/cheatmenuupdated_orig.png" width="500"></td>
  </tr>
  <tr>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/costumnight_orig.png" width="500"></td>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/paper0_orig.png" width="500"></td>
  </tr>
  <tr>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/office-updated_orig.png" width="500"></td>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/camera-updated_orig.png" width="500"></td>
  </tr>
  <tr>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/officeplush-updated_orig.png" width="500"></td>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/image_orig.png" width="500"></td>
  </tr>
</table>

## Controls
Close/Open Doors == Circle;
Light == Cross;
Open/Close Camera == Triangle;
Mute Call == Square;
Pause Game == Select;
Debug Mode == L + R;

## Building
Requires [PSPDEV](https://github.com/pspdev/pspdev/) PSP SDK on PATH:
    make clean && make
Produces EBOOT.PBP.
 
## Installing
Copy folder to ms0:/PSP/GAME/ and launch from Game menu; or open EBOOT.PBP in PPSSPP.
 
## Credits and Special Thanks
Scott Cawthon (original Five Nights at Freddy's creator), BasDEV/FreDEV (original PSP port author), CODINGBOT_STUDIO (rewrite, re-engineering and ongoing development),
OSLib MODv2 / PSPDEV authors, tools/pack_audio.py for the FPK2 packer.

!PSP Game Tester (MaxFury-939)!

This is unofficial homebrew not associated with Scott Cawthon/Steel Wool Studios or Sony Group Corporation.
Run at your own risk! It comes with no warranty of any kind. I take no responsibility for any damage or issues that may occur while using this software, 
including problems with your console, memory stick, save files, or any other data. This includes, but is not limited to, console malfunctions, 
data loss, or the loss of warranty resulting from running homebrew software. Running unsigned software on your PlayStation®Portable is entirely at your own risk. 
By choosing to do so, you accept full responsibility for any consequences that may arise.

## Original Repository
https://github.com/BasHeemskerk/FNaF-1-PSP
