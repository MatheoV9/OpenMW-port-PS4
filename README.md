<p>
  <a href="README.md"><img src="docs/en-on.svg" alt="English" height="40"></a>
  <a href="README.es.md"><img src="docs/es-off.svg" alt="Español" height="40"></a>
</p>

# OpenMW for PS4

A port of [OpenMW 0.51](https://openmw.org) for the PS4 with GoldHEN. It lets you play Morrowind natively with **your own copy** of the game.

**Port author:** MXV9

> This repo doesn't include Morrowind, and it can't help you get it.

![The launcher's Graphics tab, with a list of options and a short description of the selected one](docs/launcher-en.jpg)

## What is this?

[OpenMW](https://openmw.org) is a free, open source engine that runs *The Elder Scrolls III: Morrowind*, the RPG Bethesda released in 2002. It replaces the original program and uses the files from your copy of the game.

This project brings OpenMW to the PS4. It isn't an emulator or a stream from a PC: the game runs on the console itself. It also adds what the console version needed, such as a launcher, controller-friendly menus and a way to install mods without a PC program.

This repo holds the port's source code, for anyone who wants to read it, learn from it or improve it.

## Features

- A launcher made for the controller, with graphics settings, game options and mods. It's in English and Spanish.
- Mods, as folders or as `.7z`, `.zip` and `.rar` files that you unpack on the console. Plugins, BSA files, textures, Lua, grass and post-processing effects are supported.
- Graphics you can change while you play: press the touchpad.
- An options window you can use with the D-pad.
- Vibration and controller light that follow your health.

## What you need

- A PS4 with GoldHEN.
- Your own copy of Morrowind for PC.

## Install

1. Install the pkg with GoldHEN. Published versions are in [Releases](../../releases).
2. Copy the whole Morrowind folder from your PC to `/data/openmw/Morrowind`. It has to include `Morrowind.ini` and `Data Files`.
3. Open OpenMW, choose your language and select **Play**.

To change the language later, use the **Idioma / Language** button on the launcher's first tab. Dialogue, quests and items always use the language of your copy of Morrowind.

### Mods

Copy each mod to `/data/openmw/mods`, in its own folder or still packed, and turn it on in the launcher's **Mods** tab. You can also put them in `openmw/mods` on a USB drive. Mods that need MWSE don't work in OpenMW.

### If something goes wrong

| File | What it holds |
| --- | --- |
| `/data/openmw/ps4.log` | The last session |
| `/data/openmw/ps4-anterior.log` | The session before that |
| `/data/openmw/cierre.log` | Only exists if the program crashed |

The logs are in Spanish. Attach them when you report a problem.

## What's in each folder

| Folder | Contents |
| --- | --- |
| `src/` | New files written for the port. The launcher is in `src/openmw/apps/openmw` |
| `patches/` | Changes to files that already existed in each original project |
| `sources.txt` | Where each project comes from, and its exact commit |
| `build/` | Build scripts and settings |
| `runtime/` | Code that replaces or completes the SDK's C library |
| `pkg/` | Builds the pkg |
| `simulator/` | A Linux program that runs the PS4 executable, for testing without the console |
| `tools/` | Generators for the launcher's font and the test worlds |

The comments in the code are in Spanish.

## License

GPL v3, the same as OpenMW. Each project in `patches/` and `src/` keeps its own license. `runtime/ps4_heap.c` comes from the Shipwright port; see `runtime/LICENSE-ps4-port.txt`.

This project isn't affiliated with OpenMW, Bethesda or Sony.
