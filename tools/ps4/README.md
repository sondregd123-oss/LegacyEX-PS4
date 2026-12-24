# LegacyEX for PS4 (homebrew)

An unofficial PS4 port of [LegacyEX-PC](https://github.com/Xymifun/LegacyEX-PC), for consoles that can
run homebrew. It is not made or approved by Mojang, Microsoft, 4J Studios, Nintendo or Sony.

**No game files are included.** You need your own copy of the game. `tools/prepare.py` makes the
`assets` folder from it, as described in the main [README](../../README.md). A package built with those
files contains the game's data: keep it for your own console and don't share it.

## What works

- Graphics at 1080p, sound, saves, mash-up worlds and mini games
- DualShock 4, split screen for up to 4 signed-in users, with their PS4 names
- The PS4's own on-screen keyboard
- Online play through the lobby server
- Debug overlay: press L3 + R3 in a world

This version includes the 1.14 (Village & Pillage) update and is a test version:

- On a console, starting the game and playing in a hosted 1.14 world work.
- Joining a world hosted by the PS4 used to crash the console. The fix works in an emulator but is not
  yet confirmed on a console.
- Not tested with 1.14 yet: split screen, and saving and reloading 1.14 content. Back up
  `/data/LegacyEX/save` first; worlds saved with 1.14 may not open in older versions.

Not tested at all yet: rest mode, and split-screen speed with 3-4 players.

## Building

You need CMake, Ninja, Python 3, LLVM 18 and the
[OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain). Follow the main README
first for the libraries and the game files. Then, in PowerShell:

```powershell
$env:OO_PS4_TOOLCHAIN = "C:\path\to\OpenOrbis\PS4Toolchain"
$env:PS4_LLVM_BIN = "C:\path\to\LLVM18\bin"
cmake -S tools/pc -B build/ps4 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=tools/ps4/openorbis.cmake
cmake --build build/ps4
.\tools\ps4\make-pkg.ps1 -Eboot build\ps4\eboot.bin -Content assets -Version 01.00
```

`make-pkg.ps1` also needs the .NET Core 3.0 runtime, for OpenOrbis' PkgTool. `-Icon` and `-Background`
take your own PNG files. On the console the log is `/data/LegacyEX/log.txt`.

## Where things are

| Folder | What it is |
|---|---|
| `tools/ps4` | CMake toolchain file, shader build, package script |
| `source/platform/pc` | The platform layer; PS4 parts are in `PcPs4*.cpp` and behind `PC_PS4` |
| `source/platform/pc/ps4shaders` | PS4 versions of the renderer's shaders |
| `source/vendor/ps4gl` | [PS4GL_GNM](https://github.com/markabrazuk336-maker/PS4GL_GNM), the graphics driver, with changes |

## Credits and licence

LegacyEX-PC is by Xymifun and its contributors, and this port is under the same licence,
[GPL-3.0](../../LICENSE). PS4GL_GNM is MIT licensed; see `source/vendor/ps4gl/LICENSE` and
`THIRD_PARTY.md`.
