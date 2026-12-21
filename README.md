<p align="center">
  <img src="https://m.gjcdn.net/game-thumbnail/500/1125958-cywqz5r8-v4.webp" width="500">
</p>

# FiveNightsatFreddys-PSP
![C++20](https://img.shields.io/badge/C%2B%2B-20-saddlebrown)
![Platform](https://img.shields.io/badge/Platform-PSP-purple)
![Status](https://img.shields.io/badge/Type-Homebrew-yellow)
![Price](https://img.shields.io/badge/Price-Free-darkred)

~Welcome to your new summer job at Freddy Fazbear's Pizza, where kids and parents alike come for entertainment and food as far as the eye can see!

This page contains a port of Five Nights at Freddy's to the Sony PlayStation®Portable™ (PSP). It runs on every PSP™ model - on 2000, 3000, GO and Street with 64MB of RAM, and on 1000 with 32MB of RAM but some textures are missing due to insufficient free memory.

## About the port
Five Nights at Freddy's is a game originally created by Scott Cawthon. This unofficial PSP adaptation was initially developed by BasDEV/FreDEV and has since been extensively rewritten, redesigned and further developed by CODINGBOT_STUDIO. The project features a substantially reworked C++20 codebase, with a focus on performance, compatibility and bringing the Five Nights at Freddy's experience to the PlayStation Portable. The current version includes a redesigned audio engine, improved memory management, multithreading, an updated rendering pipeline, a reworked game state system and extensively refined gameplay mechanics.

The port aims to preserve the familiar gameplay experience of the original PC release (Steam version v1.132), including its core mechanics, animatronic behavior, camera system, random events and other recognizable gameplay elements. Considerable effort has gone into recreating the original gameplay experience while adapting the implementation to the technical limitations and capabilities of the PSP hardware.

### Adapts to PSP memory
> “32 MB models are detected and supported.”
At startup, the game probes available heap memory with real `malloc()` allocations and checks the remaining free memory. It selects `audio.bin` when there is enough memory, or the half-rate `audio_fat.bin` on lower-memory PSP-1000 systems. If loading the standard archive fails, it also falls back to the compact archive.

### Audio: a custom software mixer
> “Audio does not go through any library.”
The hand-written mixer in `source/mixer.cpp` mixes up to 32 voices in software on its own thread. It uses fixed-point resampling to convert supported source rates to 44.1 kHz, and supports 8- and 16-bit mono or stereo PCM, looping, pausing, and streamed playback. Short sounds are loaded into RAM; longer ambience and music can stream from disk in chunks, keeping their memory use low.
Audio assets are stored in a custom `FPK2` archive: a header and file directory followed by raw PCM data. The archive is built with `tools/pack_audio.py`, and its uncompressed layout avoids runtime codec work.

### Work is split across threads
> “CPU is split into dedicated threads, each with its own priority.”
The main game loop, audio mixer, audio loader, and camera texture reload work run in separate threads. The mixer uses priority `0x10`, the game loop `0x11`, and camera reloads `0x30`. This keeps background image decoding away from the render path. Camera images are decoded and cached on demand, and the night loading screen can pre-decode several images to reduce the wait when opening a feed.

### Camera feeds load on demand
> “Camera textures stream in, not all at once.”
The 11 camera feeds and their right-side variants are loaded lazily as needed and kept in a small cache. `swizzleToVRam` controls whether decoded images are placed in system RAM or video memory, depending on the rendering context. Camera feeds also include details such as scrolling wide views, interference, and Foxy’s running sequence.

### Human-readable saves
> “Saves are plain text.”
Progress is stored in `saves/freddy.txt`. The file records the current night, unlocked modes, and stars. Saves are written to a temporary file before being renamed into place. The parser skips unrecognized lines, and clamps loaded values to valid ranges, so the file is easy to inspect and straightforward to edit.

### Lean C++ and PSP graphics
> “The code is built lean.”
The project is written in modern C++20 and built with `-fno-exceptions` and `-fno-rtti` to keep the runtime lean. It prefers static allocation where practical to reduce dynamic memory use and improve predictability. Rendering uses OSLib MODv2, PSP GU (`sceGu`) display lists, and a custom framebuffer setup, with texture and VRAM management tailored to the PSP.

### Explicit game states
> “A real state machine, not spaghetti.”
Each screen is represented by an explicit state in `state::Id`, with its own handler and deliberate transitions. The flow covers the warning and menus, newspaper and night screens, office, custom night, 6 AM, power outage, jumpscare, game over, endings, and rare screens. Keeping screens separate makes the game flow easier to follow and extend.

### More details from the code
- The night clock and power drain use elapsed time from the PSP’s system tick, with a cap on unusually long frame times to prevent a single pause from advancing gameplay too far.
- Power usage is calculated from active lights, closed doors, and the camera monitor. Higher nights add extra drain, and Foxy’s knocks apply an additional penalty.
- A debug overlay can show display-list usage, VRAM use, free memory, and image RAM allocation. It can be toggled with **L + R**.
- The save system tracks unlocks and stars for the standard nights and challenge modes, including the maximum custom-night challenge.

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

**PSP Game Tester (MaxFury-939)**

This is unofficial homebrew not associated with Scott Cawthon/Steel Wool Studios or Sony Group Corporation.
Run at your own risk! It comes with no warranty of any kind. I take no responsibility for any damage or issues that may occur while using this software, 
including problems with your console, memory stick, save files, or any other data. This includes, but is not limited to, console malfunctions, 
data loss, or the loss of warranty resulting from running homebrew software. Running unsigned software on your PlayStation®Portable is entirely at your own risk. 
By choosing to do so, you accept full responsibility for any consequences that may arise.

## Original Repository
https://github.com/BasHeemskerk/FNaF-1-PSP
