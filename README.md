<p align="center">
  <img src="https://m.gjcdn.net/game-thumbnail/500/1125958-cywqz5r8-v4.webp" width="500">
</p>

# FiveNightsatFreddys-PSP
![C++20](https://img.shields.io/badge/C%2B%2B-20-saddlebrown)
![Platform](https://img.shields.io/badge/Platform-PSP-purple)
![Status](https://img.shields.io/badge/Type-Homebrew-yellow)
![Price](https://img.shields.io/badge/Price-Free-darkred)
![ItsMe](https://img.shields.io/badge/ItsMe-gold)

~𝙒𝙚𝙡𝙘𝙤𝙢𝙚 𝙩𝙤 𝙮𝙤𝙪𝙧 𝙣𝙚𝙬 𝙨𝙪𝙢𝙢𝙚𝙧 𝙟𝙤𝙗 𝙖𝙩 𝙁𝙧𝙚𝙙𝙙𝙮 𝙁𝙖𝙯𝙗𝙚𝙖𝙧'𝙨 𝙋𝙞𝙯𝙯𝙖, 𝙬𝙝𝙚𝙧𝙚 𝙠𝙞𝙙𝙨 𝙖𝙣𝙙 𝙥𝙖𝙧𝙚𝙣𝙩𝙨 𝙖𝙡𝙞𝙠𝙚 𝙘𝙤𝙢𝙚 𝙛𝙤𝙧 𝙚𝙣𝙩𝙚𝙧𝙩𝙖𝙞𝙣𝙢𝙚𝙣𝙩 𝙖𝙣𝙙 𝙛𝙤𝙤𝙙 𝙖𝙨 𝙛𝙖𝙧 𝙖𝙨 𝙩𝙝𝙚 𝙚𝙮𝙚 𝙘𝙖𝙣 𝙨𝙚𝙚!

This page contains a port of Five Nights at Freddy's to the Sony PlayStation®Portable™ (PSP). It runs on every PSP™ model - on 2000, 3000, GO and Street with 64MB of RAM, and even on 1000 with 32MB of RAM!!

## About the port
Five Nights at Freddy's is a game originally created by Scott Cawthon. This unofficial PSP adaptation was initially developed by BasDEV/FreDEV and has since been extensively rewritten, redesigned and further developed by me, CODINGBOT_STUDIO. The project features a substantially reworked C++20 codebase, with a focus on performance, compatibility and bringing the Five Nights at Freddy's experience to the PlayStation Portable. The current version includes a redesigned audio engine, improved memory management, multithreading, an updated rendering pipeline, a reworked game state system and extensively refined gameplay mechanics.

The port aims to preserve the familiar gameplay experience of the original PC release (Steam version v1.132), including its core mechanics, animatronic behavior, camera system, random events and other recognizable gameplay elements. The game logic was compared with the original Clickteam Fusion event logic and refined to match it, down to small quirks such as Foxy waiting while you watch the cameras. Considerable effort has gone into recreating the original gameplay experience while adapting the implementation to the technical limitations and capabilities of the PSP hardware.

## Fun facts and little secrets
- 🎃 **The game knows when it is Halloween.** Every time a night loads, it checks the date on your console. If it is October 31, the office gets string lights and a flickering jack-o'-lantern, just like in the original. Can't wait? Change the date in your PSP's settings!
- 🌀 **The office is curved, like on PC.** The original bends the picture to make the flat office feel like a real room. The PSP has no pixel shaders, so the port draws the scene to an off-screen buffer and then puts it on the screen as narrow vertical strips, each stretched by a different amount.
- 👃 **Freddy's nose honks.** Of course it does. Find the poster in the office and press Cross.
- 🐻 **Someone golden may visit you.** About once a second while the monitor is down, there is a 1 in 100,000 chance that he gets ready to appear. If you see him in your office, raise the monitor quickly...
- 📅 **1/9/8/7** in Custom Night does exactly what you think it does.
- 🐰 **The menu can surprise you.** There is a 1 in 1,000 chance that something else shows up before the main menu.
- 💀 **Even Game Over is not safe.** There is a 1 in 10,000 chance that the game has one last thing to show you.
- 👁️ **IT'S ME.** Hallucinations can start at random during the night.
- 🧸 **Decorate your desk.** The Unlocks menu has four plushies for your office, plus cheats for unlimited power, faster nights and showing the animatronics on the camera map.

## Under the hood

### Adapts to PSP memory
> “32 MB models are detected and supported.”

At startup, the game probes available heap memory with real `malloc()` allocations and checks the remaining free memory. It selects `audio.bin` when there is enough memory, or the smaller `audio_fat.bin` with lower sample rates on PSP-1000 systems. If loading the standard archive fails, it also falls back to the compact archive.

To fit in 32 MB, the PSP-1000 version also uses fewer animation frames and sound variants, and the camera picture is turned off while Foxy is on the run. The rules of the game stay the same.

### Curved perspective
> “A shader effect on a console without shaders.”

The effect in `source/perspective.cpp` recreates the panorama distortion of the original. The office and the camera feeds are first drawn to a separate buffer in video memory, then copied to the screen in 4-pixel-wide strips whose stretch follows a sine curve. The strip table is calculated once, and the interface is drawn on top without any distortion. You can turn the effect off in the Options menu, where the background shows a live preview.

### Audio: a custom software mixer
> “Audio does not go through any library.”

The hand-written mixer in `source/mixer.cpp` mixes up to 32 voices in software on its own thread. It uses fixed-point resampling to convert supported source rates to 44.1 kHz, and supports 8- and 16-bit mono or stereo PCM, looping, pausing, and streamed playback. Short sounds are loaded into RAM; music, phone calls and longer ambience are streamed from the memory stick in chunks, keeping their memory use low.

Audio assets are stored in a custom `FPK2` archive: a header and file directory followed by raw PCM data. The archive is built with `tools/pack_audio.py`, and its uncompressed layout avoids runtime codec work.

### All graphics in one file
> “No folder full of loose images.”

Sprites are packed into a single `FPS1` archive, `romfs/sprites.bin`, which is built with `tools/pack_sprites.py`. The images inside stay compressed as PNG and are converted to PSP texture formats when they are loaded.

### Work is split across threads
> “CPU is split into dedicated threads, each with its own priority.”

The main game loop, audio mixer, audio loader, and camera texture reload work run in separate threads. A lower number means a higher priority on the PSP: the mixer uses `0x10`, the audio loader `0x18`, the game loop the default `0x20`, and camera reloads `0x30`. Sound therefore always comes first, and background image decoding never gets in the way of the game loop. The night loading screen also pre-decodes camera images to reduce the wait when opening a feed.

### Camera feeds load on demand
> “Camera textures stream in, not all at once.”

The most common views of the 11 cameras are kept in a cache, while other images are loaded when an animatronic moves. Camera feeds also include details such as scrolling wide views, interference, a flickering light, twitching animatronics on later nights, and Foxy’s running sequence.

### Human-readable saves
> “Saves are plain text.”

Progress is stored in `saves/freddy.txt`, which records the current night, unlocked modes, and stars. Settings have their own file, `saves/options.txt`, so resetting your progress does not touch them:

```ini
[options]
perspective=1
audio=1
console_controls=0
```

Both files are first written to a temporary file and then renamed into place. If the main file is missing, the game tries to recover it from the temporary one. The parser skips unrecognized lines and limits loaded values to valid ranges, so the files are easy to inspect and straightforward to edit.

### Lean C++ and PSP graphics
> “The code is built lean.”

The project is written in modern C++20 and built with `-fno-exceptions` and `-fno-rtti` to keep the runtime lean. It prefers static allocation where practical to reduce dynamic memory use and improve predictability. Rendering uses PSP GU (`sceGu`) display lists and a custom framebuffer setup, with texture and VRAM management tailored to the PSP. Frames are swapped during vertical blank to avoid tearing.

### Explicit game states
> “A real state machine, not spaghetti.”

Each screen is represented by an explicit state in `state::Id`, with its own handler and deliberate transitions. The flow covers the warning, menu, newspaper and night screens, office, custom night, 6 AM, jumpscare, game over, endings, and rare screens. Keeping screens separate makes the game flow easier to follow and extend.

### More details from the code
- The night clock and power drain use elapsed time from the PSP’s system tick, with a cap on unusually long frame times to prevent a single hitch from advancing gameplay too far. Pausing the game stops this clock too.
- Power usage is calculated from active lights, closed doors, and the camera monitor. Later nights add extra drain, and each time Foxy knocks on the door it costs more power than the last.
- A debug overlay can show display-list usage, vertex memory, free memory, image RAM allocation, and free VRAM. It can be toggled with **L + R**.
- The save system tracks unlocks and stars for the standard nights and challenge modes, including the maximum custom-night challenge.

## Screenshots
<table>
  <tr>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/menufinal_orig.png" width="500"></td>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/optionsmenufinal_orig.png" width="500"></td>
  </tr>
  <tr>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/unlocksmenuupdated_orig.png" width="500"></td>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/costumnightupdated_orig.png" width="500"></td>
  </tr>
  <tr>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/paper0_orig.png" width="500"></td>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/office-updated_orig.png" width="500"></td>
  </tr>
  <tr>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/camera-updated_orig.png" width="500"></td>
    <td><img src="https://codingbotdeveloper.weebly.com/uploads/1/4/5/0/145067415/officeplushlatest_orig.png" width="500"></td>
  </tr>
</table>

## Controls
| Action | Button |
| --- | --- |
| Look around the office | D-Pad Left / Right |
| Close/Open Doors | Circle |
| Light (and Freddy's nose) | Cross |
| Open/Close Camera | Triangle |
| Switch cameras | D-Pad |
| Mute Call | Square |
| Pause Game | Start |
| Resume / quit to menu (when paused) | Cross / Square |
| Choose an animatronic (Custom Night) | L / R |
| Change AI level (Custom Night) | D-Pad Left / Right |
| Debug Mode | L + R |

In the main menu, press Right to reach Unlocks, then Up for Options. Holding Triangle for 2 seconds resets your progress.

## Building
Requires [PSPDEV](https://github.com/pspdev/pspdev/) PSP SDK on PATH:

    make clean && make

Produces EBOOT.PBP. Place it next to the `romfs` folder, which contains the audio and sprite archives.

## Installing
Copy the game folder to ms0:/PSP/GAME/ and launch it from the Game menu; or open EBOOT.PBP in PPSSPP. Keep the `romfs` folder next to EBOOT.PBP. The `saves` folder is created automatically.

## Credits and Special Thanks
Scott Cawthon (original Five Nights at Freddy's creator), BasDEV/FreDEV (original PSP port author), CODINGBOT_STUDIO (rewrite, re-engineering and ongoing development),
OSLib MODv2 / PSPDEV authors.

| Role | Name |
| --- | --- |
| PSP Game Tester | MaxFury-939 |

This is unofficial homebrew not associated with Scott Cawthon/Steel Wool Studios or Sony Group Corporation.
Run at your own risk! It comes with no warranty of any kind. I take no responsibility for any damage or issues that may occur while using this software, 
including problems with your console, memory stick, save files, or any other data. This includes, but is not limited to, console malfunctions, 
data loss, or the loss of warranty resulting from running homebrew software. Running unsigned software on your PlayStation®Portable is entirely at your own risk. 
By choosing to do so, you accept full responsibility for any consequences that may arise.

## Original Repository
https://github.com/BasHeemskerk/FNaF-1-PSP
