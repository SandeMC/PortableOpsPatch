# Portable Ops PPSSPP Plugin

A single PPSSPP plugin for *Metal Gear Solid: Portable Ops* that adds
right-stick camera control, analog stalking, D-pad quick equip and startup
skip. The release also includes optional 30 FPS and in-game-only 60 FPS cheat
files for *Portable Ops* and *Portable Ops Plus*.

This project contains no game data. Use it with your own legally obtained copy
of the game.

## Features

- **Right-stick camera** - the second analog stick turns the game's camera and
  aims in first person.
- **Analog stalking** - a small movement-stick tilt stalks without holding
  Triangle.
- **Quick equip** - the D-pad selects one of the four inventory slots without
  opening the item wheel. While holding a direction, L drops that slot's item
  and R sends it to base with a soldier who can deliver. The D-pad no longer
  turns the camera.
- **Skip startup** - skips the logo screens and the opening movie.
- **FPS cheats** - 30 FPS and in-game-only 60 FPS CwCheat codes for *Portable
  Ops* and *Portable Ops Plus*.

## Supported games

| Game | Region | Disc ID | Plugin | FPS cheats |
| --- | --- | --- | --- | --- |
| Portable Ops | USA | ULUS10202 | Yes | 30 / 60 FPS |
| Portable Ops | Europe | ULES00645 | Yes | 30 / 60 FPS |
| Portable Ops | Japan | ULJM05193 | Yes | 30 / 60 FPS |
| Portable Ops Plus | USA | ULUS10290 | No | 30 / 60 FPS |
| Portable Ops Plus | Europe | ULES01003 | No | 30 / 60 FPS |
| Portable Ops Plus | Japan | ULJM05261 | No | 30 / 60 FPS |

The plugin is one PRX for the three *Portable Ops* releases. It reads the disc
ID from `disc0:/PSP_GAME/PARAM.SFO` and selects the matching engine addresses
at runtime, so no region-specific PRX files are needed. The FPS cheat files are
per-game because PPSSPP loads cheats by disc ID.

## Installation

1. Download `PortableOpsPPSSPP.zip` from the GitHub Releases page.
2. Extract the zip into the PPSSPP memory stick root - the folder that contains
   `PSP/SYSTEM/`. The zip contains:

   ```text
   PSP/
     PLUGINS/
       PortableOpsPPSSPP/
         portable_ops_ppsspp.prx
         plugin.ini
         config.ini
     Cheats/
       ULUS10202.ini   ULES00645.ini   ULJM05193.ini
       ULUS10290.ini   ULES01003.ini   ULJM05261.ini
   README.md
   CHANGELOG.md
   THIRD_PARTY_NOTICES.md
   LICENSE
   ```

3. In PPSSPP, open **Settings -> System** and enable **Enable plugins**.
   Enable **Enable cheats** as well if you want the FPS cheat files.
4. Open **Settings -> Controls** and map the **right analog stick** to
   **RightAn.** for the camera. Do not also map the right stick to face buttons.
5. Start the game. In the PPSSPP log you should see lines similar to:

   ```text
   Loaded plugin: 'portable_ops_ppsspp.prx'
   PortableOpsPPSSPP: config camera=1 stalk=1 quick_equip=1 skip_logos=1 skip_movie=1
   PortableOpsPPSSPP: US region
   PortableOpsPPSSPP: controls camera=1 input=1
   PortableOpsPPSSPP: patched call_procedure at 08841f48
   PortableOpsPPSSPP: patched pad update at 08840e30
   PortableOpsPPSSPP: hooked logo update at 08bbae58
   PortableOpsPPSSPP: skipping logo screens
   PortableOpsPPSSPP: skipping opening movie
   ```

PPSSPP 2.0 or newer is recommended (tested with PPSSPP 2.0). Game data and
ISOs are not included.

## Options (`config.ini`)

Each plugin feature has its own switch in
`PSP/PLUGINS/PortableOpsPPSSPP/config.ini`:

```ini
[PortableOps]
right_stick_camera = 1
analog_stalking = 1
quick_equip = 1
skip_logos = 1
skip_opening_movie = 1
```

| Key | Default | Effect when set to `1` |
| --- | --- | --- |
| `right_stick_camera` | `1` | Right-stick camera and first-person aiming |
| `analog_stalking` | `1` | Movement-stick tilt stalks without Triangle |
| `quick_equip` | `1` | D-pad slot selection and L/R item actions |
| `skip_logos` | `1` | Skips the startup logo screens |
| `skip_opening_movie` | `1` | Skips the opening movie |

Use `0` to disable a feature. Missing files and missing keys fall back to the
defaults shown above. The plugin reads the file when the game starts; restart
the game after changing a value. Disabled features do not install their hooks.

## FPS cheats

The six files in `PSP/Cheats/` contain two disabled codes each (`_C0`). Enable
**only one** code for the running game, either from the in-game pause menu
under **Cheats** or by changing that code's `_C0` to `_C1` before starting the
game.

| Game | 60 FPS code | 30 FPS code |
| --- | --- | --- |
| Portable Ops USA / Europe | `60FPS v3 [Ingame only]` | `30FPS v4` |
| Portable Ops Japan | `60 FPS v2 [Ingame only]` | `30 FPS v2` |
| Portable Ops Plus (all regions) | `60 FPS v2 [Ingame only]` | `30 FPS v2` |

The 60 FPS codes are **in-game only**: menus and cutscenes keep their normal
speed. Do not enable both codes at once. As with any game-code cheat, timing
or effects may behave differently at a higher rate; disable the cheat if you
see problems.

## What is not included

A PPSSPP plugin runs as a PSP PRX inside the emulated PSP and can patch game
code and input, but it cannot add emulator or kernel features. The following
features from *Portable Ops Native* are therefore not part of this plugin:

- frame interpolation and renderer controls (PPSSPP provides its own display,
  resolution, texture and post-processing settings);
- difficulty override, camera coast/speed/invert/follow settings and the
  remaining camera tuning;
- Fulton recovery and crouchwalking asset conversion;
- virtual access points, GPS, local Cyber-Survival, language/voice-disc
  swapping, save importing, other-game saves, Discord status and audio mix.

## Compatibility and verification

Verified with PPSSPP 2.0 on Windows x64 and *Portable Ops* USA:

- the single PRX loads, detects the US region and installs the camera/input,
  pad-update, `call_procedure` and logo-update hooks;
- logo screens and the opening movie are skipped and the title menu is
  reached;
- `config.ini` switches enable and disable their hooks independently.

The Europe and Japan address tables are included, but only the US release has
been tested in-game so far. Android, Switchroot and other PPSSPP builds have
not been tested. In-game camera feel, stalking, quick equip and FPS cheat
timing are not covered by automated tests; they use the same game-code hooks
as the Remastered Controls PPSSPP port and Portable Ops Native. Please report
your PPSSPP version, platform, game region and log output with any issue.

## Troubleshooting

- **Plugin does not load:** confirm the file is at
  `PSP/PLUGINS/PortableOpsPPSSPP/portable_ops_ppsspp.prx` next to
  `plugin.ini` and `config.ini`, and that **Enable plugins** is on in PPSSPP.
- **Right stick does nothing:** map it to **RightAn.** in PPSSPP's controls
  settings and check that `right_stick_camera` is `1`.
- **Cheats are not listed:** confirm **Enable cheats** is on and that the
  cheat file matches the game's disc ID.
- **A feature causes trouble:** set its key to `0` in `config.ini` and restart
  the game. Set all five keys to `0` to leave the game unmodified while keeping
  the plugin installed.
- **Startup is not skipped:** check that `skip_logos` and
  `skip_opening_movie` are both `1` and restart the game after editing the
  file.

## Build

Building requires PSPDEV (`psp-gcc`, `psp-prxgen` and the PSP SDK libraries)
and `zip`:

```sh
export PSPDEV="$HOME/pspdev"
export PATH="$PSPDEV/bin:$PATH"
./build.sh
```

`build.sh` compiles `plugin/portable_ops_ppsspp.prx`, stages
`dist/PortableOpsPPSSPP/`, and creates `dist/PortableOpsPPSSPP.zip`. The zip
has the `PSP/` tree at its root, ready to extract into a memory stick.

## GitHub Actions and releases

- `.github/workflows/build.yml` builds the package on pushes to `main`, pull
  requests and manual runs, and uploads `PortableOpsPPSSPP.zip` as a workflow
  artifact.
- `.github/workflows/release.yml` runs on tags matching `v*` and manual runs.
  It builds the same zip; on a tag it creates or updates the GitHub Release
  and attaches `dist/PortableOpsPPSSPP.zip` as a release asset. A manual run
  with the `tag` input set (for example `v1.0.0`) creates or updates that
  release and attaches the zip; leave `tag` empty to only download the zip as
  a workflow artifact.

To publish a release, push a version tag:

```sh
git tag v1.0.0
git push origin v1.0.0
```

## Credits and license

This project is licensed under the GNU General Public License v3.0 or later;
see [LICENSE](LICENSE). Third-party acknowledgements and the MIT notice for
Portable Ops Native are in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

- Right-stick camera work is derived from
  [Remastered Controls](https://github.com/TheOfficialFloW/RemasteredControls)
  by TheFloW (GPLv3) and its
  [PPSSPP port](https://github.com/Kethen/RemasteredControls_MGS_PPSSPP) by
  Kethen (GPLv3).
- Quick equip and startup skip port the game-code hooks from Portable Ops
  Native (MIT, Copyright (c) 2026 Portable Ops Native contributors).
- FPS CwCheat codes were collected from the PPSSPP community (including
  Kabuto_Kun and Nitro792).
- The PPSSPP plugin format is documented in the
  [PPSSPP reference](https://www.ppsspp.org/docs/reference/plugins/).
