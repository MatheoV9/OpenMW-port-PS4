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
- Up to four mod lists, so you can switch between setups with L2 and R2.
- Graphics you can change while you play: press the touchpad. The 3D resolution can also adjust itself to keep the fps up.
- Saves you can copy to a USB drive and bring back.
- An options window you can use with the D-pad.
- Vibration and controller light that follow your health.

## What you need

- A PS4 with GoldHEN.
- Your own copy of Morrowind for PC.

## Install

You need the PC version of Morrowind. The Xbox version doesn't work.

### 1. Install the program

1. Download the pkg from [Releases](../../releases) and read that version's notes.
2. Copy it to the root of a USB drive formatted as exFAT or FAT32.
3. On the PS4, with GoldHEN running, open **Settings > Debug Settings > Game > Package Installer** and install it.

### 2. Find your Morrowind folder on the PC

- **Steam:** install the game, right-click it in your library and choose **Manage > Browse local files**.
- **GOG:** install the game. In GOG Galaxy, choose **Manage installation > Show folder**. With the offline installer, open the folder you picked when installing.
- **Discs:** install the game and its expansions on the PC, then open the folder where they were installed.

You have the right folder if it contains both of these:

```
Morrowind.ini
Data Files/
    Morrowind.esm
    Morrowind.bsa
    ...
```

Tribunal and Bloodmoon turn on by themselves if they're in `Data Files`.

### 3. Copy the game to the PS4

Copy the **whole folder**, not only `Data Files`. Choose one way:

**FTP, to the console's disk (recommended)**

1. Turn on the FTP server in GoldHEN's settings. The PC and the PS4 have to be on the same network.
2. Connect with a program such as FileZilla, using the PS4's IP address and port `2121`.
3. Copy the game to `/data/openmw/Morrowind`. Create the folders if they don't exist.

**USB drive**

1. Copy the game to the root of the drive, in a folder named `Morrowind`.
2. Plug it into the PS4 and leave it connected while you play.

With FTP it should end up like this:

```
/data/openmw/Morrowind/Morrowind.ini
/data/openmw/Morrowind/Data Files/Morrowind.esm
```

### 4. Play

1. Open OpenMW and choose your language.
2. The first tab should say **Morrowind is ready**. If it says **Morrowind is missing**, check the folder and select **Search again**.
3. Select **Play**.

If accented letters look wrong, change **Alphabet of your copy** in the **Game** tab.

To change the language later, use the **Idioma / Language** button on the launcher's first tab. Dialogue, quests and items always use the language of your copy of Morrowind.

### Mods

Copy each mod to `/data/openmw/mods`, in its own folder or still packed, and turn it on in the launcher's **Mods** tab. You can also put them in `openmw/mods` on a USB drive. Mods that need MWSE don't work in OpenMW. If a `.rar` comes in several parts, copy all of them to the same folder.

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
