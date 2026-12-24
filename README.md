# MelusinaSTG

**Naious for Windows x64 · Unofficial native recompilation by [yeiben99](https://github.com/yeiben99)**

Play EXACT’s 1990 Sharp X68000 shooter with its original 4:3 picture, or add a live stage map, equipment displays and practice tools. Two new challenges put all seven bosses on a stopwatch and the entire campaign on a single credit.

<p align="center">
  <a href="https://quiverlauncher.com/apps/naious-melusinastg">
    <img src="https://quiverlauncher.com/badges/available-on-quiver.png" alt="Available on Quiver Launcher" height="56" />
  </a>
</p>

**[Download the Windows launcher](https://github.com/yeiben99/MelusinaSTG/releases/latest/download/MelusinaSTG-Windows-x64.zip)** · [Releases and checksums](https://github.com/yeiben99/MelusinaSTG/releases) · [Controls](#controls) · [Build from source](#build-from-source)

![Crimson Talon fires a blue laser in Big Cave, with the Boss Monitor and HUD Out EX visible](docs/crimson-talon.png)

## Getting started

1. Extract the Windows ZIP and open **MelusinaSTG.exe**.
2. Drop **both Naious XDF disk images** into the launcher or select them with **Choose XDF**. The launcher recognizes the contents in either order and tells you if you picked the same disk twice.
3. Choose **Build and play**. The launcher verifies the files, prepares the tools, compiles the game and generates the seven maps and boss encounters on your PC. Allow a few minutes on the first run.
4. On subsequent runs choose **Play**. Disk changes are automatic. Keep your XDFs for future rebuilds.

You need Windows x64, .NET Framework 4.8 and your own matching X68000 disks. Each disk is 1,261,568 bytes. See the [supported SHA-256 digests](disks.txt) in Disk 0, Disk 1 order. No system ROM is required. The game disks are not included.

The first setup downloads about 201 MB of build tools if they are missing. For offline setup, use the URLs and SHA-256 digests in [tools.lock](launcher/tools.lock). Place the archives beside the launcher as `offline/compiler.zip` and `offline/python.zip`. Once installed, the game runs offline.

<details>
<summary>Launcher and local files</summary>

![The two disk slots before installation](docs/launcher.png)

**Open folder** takes you to `%LOCALAPPDATA%\MelusinaSTG`. The game lives in `PC`, along with `display.ini`, `rankings.txt` and the `Replays` folder. A rebuild carries these files and your installed music forward and keeps a backup of the previous installation. If compilation fails, check `build.log` in the installation folder.

</details>

## Choose a starting setup

Highlight **Game Start** and press **left or right**. The side panel previews the settings. **Enhanced** is selected on first launch. Choose the game’s difficulty separately in **Configuration**.

| Preset | What you start with |
| --- | --- |
| **Original** | Centered 4:3 picture, original HUD, full backgrounds and standard collisions. The side panel, assists and rewind are off. |
| **Enhanced** | HUD Out EX, a 16× stage radar and 75% background opacity. Pickup Guide, Entry Warnings, Small Hitbox, Focus Move, Option Select and rewind are enabled. |
| **Relaxed** | Everything in Enhanced, plus infinite lives, maximum weapons, an Option and translucent filled hitboxes. You can still take damage. |

All three start with 31 kHz scanlines at 55% intensity, an RGB stripe mask and soft curvature. Change any of these in **Pause → Visual**. Quick Advance, Invincibility and Big Power start off in all three presets.

## Extra Modes

Select **Extra Modes** under Game Start. Enter a name of up to ten characters with the keyboard or the controller grid.

| Mode | Rules and local records |
| --- | --- |
| **Boss Rush** | Fight the seven stage bosses in order with three lives total. Only a clear enters the time ranking. The clock counts combat and respawns, excluding pauses, victory effects, rewards and READY transitions. |
| **1CC** | Start at stage 1 with the original HUD and one credit. No continues. The table records your score and last stage, or **ALL** for a clear. Skip the ending to go straight to results. |
| **Rankings** | Switch between the ten fastest Boss Rush clears and ten highest 1CC scores. Stage progress breaks score ties in 1CC. |

Boss Rush starts you with all four weapons at level 1 and Flank. The first four victories upgrade Vulcan, Wideshot, Laser and Homing in that order. The fifth awards a shield and the sixth equips an Option. Weapon upgrades survive a lost life. Points do not grant extra lives in this mode.

Both challenges use Normal difficulty and disable assists, cheats, rewind and speed changes. Pause still lets you adjust the CRT image, fullscreen and V-sync. Quitting a run early discards it.

## Display, HUD and radar

![The Aster with live terrain, stage progress and points to the next life](docs/stage-radar.png)

Open **Pause → Visual** during a normal game. Hold **X** on an Xbox controller or **Shift** on the keyboard to preview the frozen scene while adjusting the picture.

- **Game Side** places the 4:3 playfield on the left or right. **Off** centers it, restores the original HUD and turns off the side panel and assists. Switch back to a side to enable those options again.
- **HUD In** keeps the original overlay. **HUD Out** moves the original elements above and below the action. **HUD Out EX** adds redesigned weapon icons and levels, shield duration and the active Option formation.
- **Stage Radar** follows the ship through horizontal and vertical scrolling. It shows the camera area, moving terrain, upcoming pickups, hidden lives, stage progress, difficulty and points remaining until the next 1‑UP. Zoom cycles from 1× to 32×. In The Aster, the radar tracks the moving floor and ceiling independently.
- **Boss Monitor** replaces the map during boss fights. It shows the boss name, current and maximum HP, a percentage and a health bar. Outside a stage the panel identifies the current sequence.
- **CRT controls** combine 15 or 31 kHz scanlines, adjustable intensity, RGB stripe or slot mask and flat, soft or round curvature. Each filter can be turned off.
- **Background Opacity** dims the parallax layers in 25% steps down to black. Foreground terrain and sprites stay visible. Fullscreen and V-sync are independent switches.

## Assists and practice

| Option | In play |
| --- | --- |
| **Pickup Guide** | Fading rings show nearby weapons, equipment and lives. A dotted line connects the ship to the item. |
| **Entry Warnings** | Glowing markers give roughly two seconds of warning for selected waves, ambushes and moving traps across the seven stages. Ordinary bullets and lasers are excluded. |
| **Hitbox View** | Choose off, outlines or translucent fills. Colors distinguish the ship, friendly shots, enemies, hostile fire and walls. Highlight the row in pause to see the legend. |
| **Small Hitbox** | Reduces the ship’s vulnerable area to a 2 × 2 core, independently of Hitbox View. |
| **Focus Move** | Hold LB or Shift for half-speed ship movement. Scrolling, enemies, shots and music keep their pace. |
| **Option Select** | Once you have an Option, cycle through Flank, Swing, Orbit and Trail with RB or C. |
| **Quick Advance** | Go straight to the next stage after a clear. Skip the result screen and briefing while keeping equipment, lives, points and extra-life progress. |

**Rewind** is available in Enhanced and Relaxed. Hold LT or R to go back up to ten seconds within the current stage. Release to resume from that point. Restarting or changing stages resets the history.

### Cheats

**Infinite Lives** preserves your stock on death. **Invincibility** prevents damage. **Go to Stage** asks for confirmation before jumping to any of the seven stages. Choose your current stage to restart it.

**All Weapons** keeps all four weapons at level 2 and preserves your Option formation through death. It supplies an Option if you have none. Shields still come from pickups. **Big Power** destroys each vulnerable target in one hit. Multi-part bosses retain their separate targets and invulnerable phases.

**Game Speed** runs from 50% to 200% in steps of 25%. Press A or Enter on the slider to return to 100%. Music keeps its pitch.

## Sound

The recompiled EMDEX music driver uses the disk data for real-time YM2151 FM synthesis and ADPCM sample playback. **Pause → Audio** has separate master, FM and ADPCM levels. Preview loops up to six seconds of recent audio while you compare settings.

| X68000 profile | Sound |
| --- | --- |
| **Line Out** | Stereo line output, the default |
| **Internal** | Built-in mono speaker with a narrower frequency range |
| **CRT Monitor** | Monitor speakers with reduced stereo separation |
| **Headphones** | Front headphone output |
| **Direct** | Chip mix without the analog output filters |

**Big Band** comes built into the Windows launcher. All 21 arrangements install automatically, including on an existing installation. If you installed a copy without music, close the game and run the current launcher once. Your settings, rankings and replays stay in place. No rebuild or separate soundtrack download is needed.

Switch between **X68000** and **Big Band** with **LB / RB** or **Q / E** at the title screen, or change Soundtrack in **Pause → Audio**. Big Band has separate music and effects levels and disables the X68000 output profiles. Stage, boss and briefing music loops. The opening, ending and jingles play once. Music 19 uses the original sound.

## Extras and preservation

- **Controls** shows an illustrated keyboard, Xbox, PlayStation or Switch layout based on the device SDL recognizes.
- **Field Manual** covers the ship, weapons, Options, enemies and setting in ten chapters. Illustrations come from your disks. The guide draws on [EXACT’s Japanese manual](https://archive.org/details/naious-sharp-x68000-hiresscans).
- **Creators** lets you scroll through translated excerpts from the signed disk notes by Ohira, Saegusa, Toyoda and Yamamoto. The questions organize the original notes by subject.
- **Cinema** replays the original opening and ending. You can also skip the opening at startup.
- **Archive** collects disk artwork, pilot letters, hidden dialogue, notes on cut content and the alternate opening cue **Music 19**. Choose between tracks 18 and 19 and play the opening to compare them.

The Archive also exposes **WINK** for stage selection through stage 7, **WINK Extra** for respawns without losing lives and **Option Generator** for creating, cycling or removing an Option. **Demo Theater** plays the original recorded inputs. **Recording Mode** saves your own short input runs to local `.njr` files. Play them back in **My Replays**.

## Controls

| Action | Keyboard | Xbox layout |
| --- | --- | --- |
| Move or navigate | Arrow keys | D-pad or left stick |
| Confirm or skip the opening | Enter, Z or Space | A |
| Fire | Z or Space | A |
| Change weapon or go back | X | B |
| Focus Move | Hold Shift | Hold LB |
| Change Option formation | C | RB |
| Remove Option with Generator | V | Right stick click |
| Rewind | Hold R | Hold LT |
| Cycle radar zoom | E | RT |
| Cycle HUD | F4 | Y |
| Change Game Side | F2 | Pause → Visual |
| PC pause menu | Esc, P or Pause | Menu / Start |
| Original X68000 pause | — | View / Select |
| Switch tabs or title soundtrack | Q / E | LB / RB |
| Open Extras from the title | Tab | X |
| Fullscreen | F11 | Pause → Visual |
| V-sync | F3 | Pause → Visual |
| Master volume | − / = | Pause → Audio |

The original pause blocks the PC pause until you resume. Use **Return to Title** in the PC pause menu to leave the current game without closing the program.

## Languages

The launcher and the game start in English and remember their language settings independently. Use the launcher’s lower-right menu and the game’s **Language** row on the title screen.

English · 日本語 · Español · Français · Italiano · Deutsch · 简体中文 · 繁體中文 · 한국어 · Português (Brasil)

The in-game translations cover menus, mission briefings, Extras, the opening and the ending. Fusion Pixel supplies additional glyphs, including those needed in place of the X68000 character ROM.

## Build from source

The launcher translates the original 68000 modules into Windows x64 assembly with [compile68.py](compile68.py). The C++ runtime implements the processor operations, video layers, input and sound hardware. The build also extracts stage terrain and prepares the seven boss encounters from the supplied disks.

To build the launcher on Windows, install a .NET SDK, .NET Framework 4.8, Python 3 and MSYS2 UCRT64 with GCC 15 or later, SDL2, libpng and zlib. Set `MINGW_BIN` to your UCRT64 bin directory and put it first in your PATH. The soundtrack is distributed in the Windows release. The build looks for the prepared album under `%LOCALAPPDATA%\MelusinaSTG\PC\Music\Big Band` by default. To use an existing prepared copy elsewhere, set `MELUSINA_ALBUM` to the directory containing `album.txt` and the 21 MP3 files. Run from the repository root in PowerShell.

```powershell
.\launcher\make.ps1
python -B launcher/release.py
```

The executable is in `build/setup` and the Windows package is in `build/release`. Building the launcher needs no game files. For the game itself, launch the executable and supply your disks. The pinned LLVM-MinGW and Python archives are verified locally.

## Credits

Windows port and launcher by **[yeiben99](https://github.com/yeiben99)**. Naious, its logo, opening art and game imagery are from **EXACT’s 1990 X68000 release**. MelusinaSTG is an independent fan project.

Thanks to the authors of [ymfm](vendor/ymfm/LICENSE), [dr_mp3](vendor/dr_mp3.h), [Fusion Pixel](i18n/Fusion-Pixel-LICENSE.txt), SDL2, libpng and zlib. The Windows ZIP includes their license notices.
