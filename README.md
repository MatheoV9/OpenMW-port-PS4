<p>
  <a href="README.md"><img src="docs/en-on.svg" alt="English" height="40"></a>
  <a href="README.es.md"><img src="docs/es-off.svg" alt="Español" height="40"></a>
</p>

# OpenMW for PS4

A port of [OpenMW 0.51](https://openmw.org) for the PS4 with GoldHEN. It lets you play Morrowind natively with **your own copy** of the game.

**Port author:** MXV9

> This repo doesn't include Morrowind or any Sony modules, and it can't help you get them.

![The launcher's Graphics tab, with a list of options and a short description of the selected one](docs/launcher-en.jpg)

## Features

- A launcher made for the controller, with graphics settings, game options and mods. It's in English and Spanish.
- Mods, as folders or as `.7z`, `.zip` and `.rar` files that you unpack on the console. Plugins, BSA files, textures, Lua, grass and post-processing effects are supported.
- Graphics you can change while you play: press the touchpad.
- An options window you can use with the D-pad.
- Vibration and controller light that follow your health.

## What you need

- A PS4 with GoldHEN.
- Your own copy of Morrowind for PC.
- `libScePigletv2VSH.sprx` and `libSceShaccVSH.sprx`, decrypted, from your own console. The program needs them to draw. They belong to Sony, so please don't ask for them or share them here.

## Install

1. Install the pkg with GoldHEN. Published versions are in [Releases](../../releases).
2. Copy the two `.sprx` files to `/data/openmw/modules`.
3. Copy the whole Morrowind folder from your PC to `/data/openmw/Morrowind`. It has to include `Morrowind.ini` and `Data Files`.
4. Open OpenMW, choose your language and select **Play**.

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

## Building

This command downloads every project at its exact commit, applies its patch and adds the new files:

```
build/fetch.sh sources
```

You also need the [OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) SDK at commit `0a1aaf9dd4a92695538bdeb09fb056d06dd11725`, with `openorbis.patch` applied, and LLVM 18.

**This isn't a one-step build yet.** The scripts use fixed paths (`/home/claude/mw`), and nobody has run the whole process from scratch on another machine. Use them as an exact reference for how each part was built.

`pkg/hacer.sh` builds a pkg without Sony modules, which is the only kind you can share. With `MODULOS=/folder` it puts your own `.sprx` files inside, for your console only.

## License

GPL v3, the same as OpenMW. Each project in `patches/` and `src/` keeps its own license. `runtime/ps4_heap.c` comes from the Shipwright port; see `runtime/LICENSE-ps4-port.txt`.

This project isn't affiliated with OpenMW, Bethesda or Sony.
