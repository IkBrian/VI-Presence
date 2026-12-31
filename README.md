<div align="center">

<img src="docs/modpage/banner.png" width="100%" alt="VI-Presence: Discord Rich Presence for GTA VI">

# VI-Presence

**Live Discord Rich Presence for *Grand Theft Auto VI* on PC (game build `1.0.2.1`)**<br>
*Where you are, what you're doing, what you drive, who you play and how much money you have, on your Discord profile. One DLL, nothing else to install.*

<a href="https://github.com/IkBrian/VI-Presence/releases/latest"><img src="https://img.shields.io/badge/Download-VI--Presence.dll-c9349b?style=for-the-badge&logo=discord&logoColor=white" alt="Download VI-Presence.dll"></a>

[![Release](https://img.shields.io/github/v/release/IkBrian/VI-Presence?style=flat-square&color=c9349b&label=release&labelColor=1d0a33)](https://github.com/IkBrian/VI-Presence/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/IkBrian/VI-Presence/total?style=flat-square&color=8e2a8c&labelColor=1d0a33)](https://github.com/IkBrian/VI-Presence/releases)
![Read-only](https://img.shields.io/badge/game-read--only-4fe0a6?style=flat-square&labelColor=1d0a33)
![One DLL](https://img.shields.io/badge/install-one_DLL-ff9b55?style=flat-square&labelColor=1d0a33)
![Runner compatible](https://img.shields.io/badge/runner-compatible-b56bff?style=flat-square&labelColor=1d0a33)
[![License](https://img.shields.io/github/license/IkBrian/VI-Presence?style=flat-square&color=f36a78&labelColor=1d0a33)](LICENSE)

**[Preview](#preview)** · **[Features](#features)** · **[Install](#install)** · **[Update](#update)** ·
**[Settings](#settings)** · **[Troubleshooting](#troubleshooting)** · **[More mods](#more-gta-vi-mods)**

</div>

---

## Preview

<div align="center">

<a href="https://www.youtube.com/watch?v=4OEafRzNrEY"><img src="https://img.youtube.com/vi/4OEafRzNrEY/maxresdefault.jpg" width="600" alt="Watch the VI-Presence update video on YouTube"></a><br>
<sub>▶ <b><a href="https://www.youtube.com/watch?v=4OEafRzNrEY">Watch the update video</a></b> (49 seconds)</sub>

<br><br>

<table>
<tr>
<td align="center"><img src="docs/menu-look.png" width="270" alt="The F12 window on the Look page, with the live Discord card on top"><br><sub><b>F12</b>: pick a look</sub></td>
<td align="center"><img src="docs/menu-lines.png" width="270" alt="The F12 window on the Lines page, with clickable parts"><br><sub>Build your own lines</sub></td>
<td align="center"><img src="docs/menu-options.png" width="270" alt="The F12 window on the Options page"><br><sub>Clock, speed, game name and more</sub></td>
</tr>
</table>

<table>
<tr>
<td align="center"><img src="docs/preview-lucia.png" width="270" alt="Driving, playing as Lucia with three wanted stars"><br><sub><b>Driving</b>, with wanted stars</sub></td>
<td align="center"><img src="docs/preview-time-mission.png" width="270" alt="Mission: Credit Check at 10:15, playing as Jason"><br><sub><b>Mission</b> names and the clock</sub></td>
<td align="center"><img src="docs/preview-time-flying.png" width="270" alt="Flying at 19:30, Sunset flight with the crew"><br><sub>Your <b>own text</b></sub></td>
</tr>
</table>

</div>

---

## Features

- **160 map regions:** the game's own region borders. *Exploring Vice City*, *Driving through Hamlet*,
  *Sailing through Catalan Bay*, plus the neighborhood if you like (*Bayside*, *Ocean Beach*, *Little Cuba*).
- **329 vehicles by name, and speed:** *Bravado Bison · 72 mph*. Cars say *Driving*, motorcycles and quads *Riding*,
  bicycles *Cycling*, boats *Sailing*, planes and helicopters *Flying*, and in the water you're *Swimming*.
- **Weather, hurricanes included:** 168 weather types, named the way the in-game weather app does:
  *Sunny*, *Rainy*, *Thunderstorm*, *Tropical storm*, *Hurricane*.
- **Missions and wanted stars:** 105 story missions by name (*Mission: Credit Check*), and one ★ per wanted star.
- **Money and story progress:** your cash, bank balance and bag money (*$1,009 · Bank $99,097 · Bag $480*), and how far
  you are in the story (*45.5% complete*, or *46%* without the decimal). Each character has their own money, like in the game.
- **Jason or Lucia:** the text and the corner picture follow you within about 2 seconds when you switch. You can hide the
  picture if you only want the game logo.
- **In-game settings window (F12):** pick a look, build your own lines with clicks, and watch your Discord card update
  live. Every change applies right away. It also tells you when a new version is out.
- **Your PC port, if you like:** the port you play on and its version, read from its own window title and files.
- **6 ready-made looks:** Default, Minimal, Clock, Driver, Full and Streamer (never shows where you are).
- **One DLL, read-only:** no script loader or other mods needed. It only reads game memory and never writes to or hooks
  the game.

---

## Compatibility

| | |
| :--- | :--- |
| **Game** | GTA VI PC, build **1.0.2.1** (on other builds you still get *Playing GTA VI* with a timer) |
| **Runner** | Any runner that runs this build and loads DLLs from its `mods` folder |
| **Discord** | The Discord desktop app on the same PC (on Linux: Discord, or Vesktop with arRPC on) |
| **System** | Windows 10 or 11, or Linux through Wine / Proton |

---

## Install

> [!TIP]
> Three steps, about a minute.

1. **Download** `VI-Presence.dll` from the [latest release](https://github.com/IkBrian/VI-Presence/releases/latest).
2. **Drop it** in your runner's `mods` folder.
3. **Play.** Have the **Discord desktop app** open, with *Settings → Activity Privacy → Share your detected activities* on,
   and start the game. Your status shows up within a few seconds.

To remove it, close the game and delete `VI-Presence.dll` (and `VI-Presence.ini`, if you like) from the `mods` folder.

## Update

1. Close the game.
2. Replace `VI-Presence.dll` in your `mods` folder with the new one.

From 1.5.2 on, the F12 window shows a bar when a new version is out, with a download link.

Your `VI-Presence.ini` stays as it is. New options use their default until you change them in the F12 window.

> [!NOTE]
> **Updating from 1.3.0 or older?** Your old `VI-Presence.ini` still says *Exploring Leonida*. Delete it once to get the
> area names, or put `{region}` in your own texts, e.g. `DrivingText=Driving through {region}`.

---

## Settings

You can change everything while you play, without restarting the game.

### In the game: press F12

Press **F12** while the game is in front to open the VI-Presence window. Your Discord card sits at the top and shows
exactly what your friends see, updated live. Below it are three tabs:

| Tab | What you can do |
| :--- | :--- |
| **Look** | Pick one of the 6 looks, or *Your own* |
| **Lines** | Click parts to add them to line 2 or 3 (activity, character, stars, clock, town, neighborhood, vehicle, speed, weather, cash, bank, bag money, story %, build), click them again to take them off, or add your own words. Story % and Build get a choice of their own under the line: with or without the decimal, with or without the version |
| **Options** | Game name with or without *(PC)*, the character picture shown or hidden, 24h or 12h clock, mph or km/h, the separator, the *Get VI-Presence* button and the update check |

Every click applies right away. Your Discord status follows within a few seconds. If the mouse is locked to the game,
unlock it first with your runner's cursor key (**F6** in VODKA). Press **F12** or **Esc** to close the window.

The window is its own small window on top of the game. It doesn't draw inside the game, so it works in windowed and
borderless fullscreen.

### With the settings file

The F12 window writes to **`VI-Presence.ini`** in your `mods` folder. You can also edit that file with Notepad: change the
text after the `=`, save, and your status changes within a few seconds. Lines starting with `;` are notes. Delete the file
to go back to the defaults.

<details>
<summary><b>Looks (presets)</b></summary>

<br>

Set `Preset` to one of these names, for example `Preset=driver`. Leave it empty to use your own `Line2` and `Line3`.

| Preset | Line 2 | Line 3 |
| --- | --- | --- |
| `default` | Driving through Vice City | Playing as Lucia · ★★ |
| `minimal` | Driving through Vice City | |
| `clock` | Driving through Vice City | Playing as Lucia · 14:05 · ★★ |
| `driver` | Driving through Vice City | Bravado Bison · 72 mph · ★★ |
| `full` | Driving through Vice City · 14:05 | Playing as Lucia · Bravado Bison · 72 mph · ★★ |
| `streamer` | Driving through Leonida | Playing as Lucia *(never shows where you are)* |

</details>

<details>
<summary><b>Parts for your own lines</b></summary>

<br>

With `Preset` empty, set `Line2` and `Line3` to one or more parts joined with `+`, e.g. `Line3=vehicle+speed+stars`.

| Part | Shows |
| --- | --- |
| `activity` | Exploring / Driving / Riding / Cycling / Flying / Sailing / Swimming in the area you're in, or the mission |
| `character` | Playing as Jason / Playing as Lucia |
| `stars` | Your wanted stars, e.g. ★★★ (nothing while you're not wanted) |
| `time` | The in-game clock, e.g. 14:05 (or 2:05 PM with `TimeFormat=12h`) |
| `region` | The town or area, e.g. Vice City or Hamlet (the water while on a boat or swimming) |
| `place` | The neighborhood or island, e.g. Bayside or Ocean Beach |
| `vehicle` | The vehicle you're in, e.g. Bravado Bison (nothing on foot) |
| `speed` | How fast you go, e.g. 72 mph (or km/h with `SpeedUnit=kmh`) |
| `weather` | Sunny, Rainy, Thunderstorm, Tropical storm, Hurricane, ... |
| `cash` | The cash you carry, e.g. $1,009 |
| `bank` | Your bank balance, e.g. Bank $99,097 |
| `bag` | The money in the bags you carry, e.g. Bag $480 (nothing without a bag) |
| `progress` | How far you are in the story, from your last save, e.g. 45.5% complete (46% with `ProgressDecimal=no`) |
| `build` | The PC port you play on and its version, e.g. *Name v1.3.1* (only the name with `BuildVersion=no`) |
| anything else | Your own text, exactly as you typed it |

Leave a line empty (`Line3=`) to hide it.

</details>

<details>
<summary><b>The full default <code>VI-Presence.ini</code></b></summary>

<br>

```ini
[Lines]
Preset=
Line2=activity
Line3=character+stars
Separator=" · "
BuildVersion=yes
BuildName=
TimeFormat=24h
ProgressDecimal=yes
SpeedUnit=mph
ShowPC=yes
CharacterPicture=yes

[Text]
MenuText=In the main menu
MissionFormat=Mission: %s
MissionText=On a mission
ExploringText=Exploring {region}
DrivingText=Driving through {region}
FlyingText=Flying over {region}
SailingText=Sailing through {region}
RidingText=Riding through {region}
CyclingText=Cycling through {region}
SwimmingText=Swimming in {region}
RegionFallback=Leonida
JasonText=Playing as Jason
LuciaText=Playing as Lucia
StarText=★
CashFormat=$%s
BankFormat=Bank $%s
BagFormat=Bag $%s
ProgressFormat=%s complete

[Buttons]
Button1Label=Get VI-Presence
Button1Url=https://github.com/IkBrian/VI-Presence
Button2Label=
Button2Url=

[Updates]
CheckUpdates=yes
```

- **`Separator`** goes between joined parts. Keep the quotes if it starts or ends with a space.
- **`BuildVersion=no`** shows only your port's name, without its version (also in the F12 window, under the Build part in *Lines*).
- **`BuildName=`** is for your own port name, if the one it finds is wrong. Empty finds it for you.
- **`ProgressDecimal=no`** shows *46% complete* instead of *45.5% complete* (also in the F12 window, under the Story % part in *Lines*).
- **`ShowPC=no`** shows *Grand Theft Auto VI* instead of *Grand Theft Auto VI (PC)*.
- **`CharacterPicture=no`** leaves out the Jason or Lucia picture in the corner of the game logo (also in the F12 window under *Options*).
- **`[Text]`** has every message, so you can reword anything. `%s` is the mission name, `{region}` the area you're in,
  and `RegionFallback` is used where there's no name (and always with `Preset=streamer`). In `CashFormat`, `BankFormat`
  and `BagFormat`, `%s` is the amount; in `ProgressFormat` it's the percentage.
- **`[Buttons]`** sets up to two buttons. The URL must start with `https://`. Leave a label empty to remove its button.
- **`CheckUpdates=no`** turns off the update check (also in the F12 window under *Options*).

</details>

---

## Troubleshooting

<details>
<summary><b>Common problems</b></summary>

<br>

- **Nothing shows on Discord:** use the Discord **desktop app** (not the browser), and turn on *Settings → Activity
  Privacy → Share your detected activities*.
- **It only says *Playing GTA VI* with a timer:** your game isn't build 1.0.2.1, so the live info stays off to keep the
  game safe.
- **Nothing shows on Linux:** use the Discord desktop app (regular, Flatpak or Snap), or Vesktop with *arRPC / Rich
  Presence* turned on in its settings. The log line starting with `Wine:` lists where the mod looked.
- **F12 does nothing:** the game window has to be in front when you press it.
- **I can't click in the window:** unlock the mouse with your runner's cursor key (**F6** in VODKA) first.
- **The game minimizes when the window opens:** switch the game to *borderless* or *windowed* instead of exclusive
  fullscreen.
- **Money or story % doesn't show:** money shows once you're in the game (not in the main menu), and bag money only
  while you carry a bag. Story % comes from your last save, so save once if it's missing.
- **My antivirus flags the DLL:** several scanners, Microsoft Defender included, flag some releases. We believe these are
  false positives ([#5](https://github.com/IkBrian/VI-Presence/issues/5)). Only download from the
  [releases page](https://github.com/IkBrian/VI-Presence/releases), and check that your file was built from this source with
  `gh attestation verify VI-Presence.dll --repo IkBrian/VI-Presence`. You can also build it yourself.
- **Something else:** look in `mods\VI-Presence.log` and [open an issue](https://github.com/IkBrian/VI-Presence/issues)
  with it.

</details>

---

## Safe by design

- **Read-only:** it only reads game memory. It never writes to the game, hooks it or calls game code.
- **Checked reads:** its game addresses are only used when the game file is exactly build 1.0.2.1, and every read is
  guarded so a bad address can't crash the game. If anything doesn't match, it falls back to the basic presence.
- **Local only:** it talks to Discord through the Discord app on your PC and collects nothing. The only downloads are the
  card pictures in the F12 window, from the same links Discord shows, and one update check on GitHub per game start
  (which you can turn off). Story % is read from your own save file, which never leaves your PC. The Build part only
  reads your port's window title, a few text files in its folder and the product name of the programs there.
- **Verifiable downloads:** every release is built by GitHub Actions from the tagged source, with a `SHA256SUMS.txt`
  and a [build attestation](https://github.com/IkBrian/VI-Presence/attestations). Check a download with
  `gh attestation verify VI-Presence.dll --repo IkBrian/VI-Presence`.

## Coming soon

| | |
| --- | --- |
| 🚕 **Passenger and cutscenes** | *Riding along* and *Watching a cutscene* |

---

## For developers

<details>
<summary><b>Build from source</b></summary>

<br>

You need Visual Studio (or the Build Tools) with the **C++ desktop** workload, and the Dear ImGui submodule:

```bat
git submodule update --init
build.bat
```

This creates `VI-Presence.dll`. To also copy it into a runner's `mods` folder, set `VODKA_DIR` to the runner's folder first:

```bat
set VODKA_DIR=C:\Games\YourRunner
build.bat
```

- The defaults, the images and the Discord app ID are at the top of [`VI-Presence.cpp`](VI-Presence.cpp).
- The F12 window is [`menu.cpp`](menu.cpp). Mission titles live in [`missions.h`](missions.h).
- The weather, vehicle and region tables are generated by [`tools/gen_data.py`](tools/gen_data.py).
- Test without the game: `rundll32 VI-Presence.dll,Test` shows the presence and opens the F12 window.
- Under Wine the F12 window uses OpenGL instead of Direct3D 11; set `VIPRESENCE_GL=1` to try that path on Windows.

</details>

<div align="center">

## More GTA VI mods

<sub>All free and open source, and they work together on game build 1.0.2.1.</sub>

<table>
<tr>
<td align="center" width="50%" valign="top">
<a href="https://github.com/IkBrian/VI-Trainer"><img src="https://raw.githubusercontent.com/IkBrian/VI-Trainer/main/docs/store/banner.png" alt="VI Trainer"></a><br>
<b><a href="https://github.com/IkBrian/VI-Trainer">VI Trainer</a></b><br>
<sub>God mode, noclip, 329 vehicles, 106 weapons, a gravity gun and teleports</sub><br><br>
<a href="https://github.com/IkBrian/VI-Trainer/releases/latest"><img src="https://img.shields.io/badge/Download-c9349b?style=flat-square" alt="Download VI Trainer"></a>
</td>
<td align="center" width="50%" valign="top">
<a href="https://github.com/IkBrian/VI-Presence"><img src="docs/modpage/banner.png" alt="VI-Presence"></a><br>
<b>VI-Presence</b><br>
<sub>Discord Rich Presence: where you are, your mission, vehicle, weather, money and character</sub><br><br>
<img src="https://img.shields.io/badge/you're_here-555?style=flat-square" alt="You're here">
</td>
</tr>
<tr>
<td align="center" width="50%" valign="top">
<a href="https://github.com/IkBrian/VI-CopBlips"><img src="https://raw.githubusercontent.com/IkBrian/VI-CopBlips/main/docs/modpage/banner.png" alt="VI-CopBlips"></a><br>
<b><a href="https://github.com/IkBrian/VI-CopBlips">VI-CopBlips</a></b><br>
<sub>Red and blue flashing cop dots back on the minimap</sub><br><br>
<a href="https://github.com/IkBrian/VI-CopBlips/releases/latest"><img src="https://img.shields.io/badge/Download-c9349b?style=flat-square" alt="Download VI-CopBlips"></a>
</td>
<td align="center" width="50%" valign="top">
<a href="https://github.com/IkBrian/VI-SeaLevel"><img src="https://raw.githubusercontent.com/IkBrian/VI-SeaLevel/main/docs/banner.png" alt="VI-SeaLevel"></a><br>
<b><a href="https://github.com/IkBrian/VI-SeaLevel">VI-SeaLevel</a></b><br>
<sub>Flood the streets, or drain the sea to walk the seabed</sub><br><br>
<a href="https://github.com/IkBrian/VI-SeaLevel/releases/latest"><img src="https://img.shields.io/badge/Download-c9349b?style=flat-square" alt="Download VI-SeaLevel"></a>
</td>
</tr>
<tr>
<td align="center" colspan="2" valign="top">
<a href="https://github.com/IkBrian/VI-Snow"><img src="https://raw.githubusercontent.com/IkBrian/VI-Snow/main/docs/banner.png" width="50%" alt="VI-Snow"></a><br>
<b><a href="https://github.com/IkBrian/VI-Snow">VI-Snow</a></b><br>
<sub>Let it snow in Leonida: snow on the ground and falling snow, on and off with F11</sub><br><br>
<a href="https://github.com/IkBrian/VI-Snow/releases/latest"><img src="https://img.shields.io/badge/Download-c9349b?style=flat-square" alt="Download VI-Snow"></a>
</td>
</tr>
</table>

</div>

## Credits

- Game memory research and the mission list come from **[VISE](https://github.com/letilav0/VISE)** (MIT).
- Vehicle names come from **[gta6master](https://github.com/oakboat/gta6master)** (MIT).
- The character picture option, Story % without a decimal and the Build part were added by
  **[Smiiiles](https://github.com/Smiiiles)** ([#2](https://github.com/IkBrian/VI-Presence/pull/2), [#3](https://github.com/IkBrian/VI-Presence/pull/3), [#4](https://github.com/IkBrian/VI-Presence/pull/4)),
  who also added support for native ports with a larger game image ([#6](https://github.com/IkBrian/VI-Presence/pull/6)) and
  better port names with `BuildName` ([#7](https://github.com/IkBrian/VI-Presence/pull/7)), and reported the antivirus false
  positives ([#5](https://github.com/IkBrian/VI-Presence/issues/5)).
- See [`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt) for all licenses.
- Made by **[IkBrian](https://github.com/IkBrian)**.

---

<div align="center">

<sub>Released under the <a href="LICENSE">MIT License</a>.</sub><br>
<sub>VI-Presence is a fan project and isn't affiliated with Rockstar Games or Take-Two Interactive. Grand Theft Auto,
GTA VI and the character art are trademarks and © of Rockstar Games.</sub>

<sub>PortWatch verification: portwatch-verify-m6642jpaqcep</sub>

</div>
