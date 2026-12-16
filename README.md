# Portable Ops PPSSPP Plugin

A single PPSSPP plugin for Metal Gear Solid: Portable Ops, plus in-game-only
30/60 FPS cheats for Portable Ops and Portable Ops Plus.

## Features

- **Right-stick camera** — the second analog stick turns the game's own camera
  and aims in first person. Map the right stick to **RightAn.** in PPSSPP.
- **Analog stalking** — a small movement-stick tilt stalks without pressing
  Triangle.
- **Quick equip** — the D-pad picks one of the four inventory slots without
  opening the item wheel. Holding a direction, L drops that slot's item and R
  sends it to base with a soldier who can deliver. The D-pad no longer turns
  the camera.
- **Skip startup** — skips the logo screens and opening movie.
- **FPS cheats** — 30 FPS and gameplay-only 60 FPS for PO US/EU/JP and PO+
  US/EU/JP. The 60 FPS entries are the **Ingame only** conditional codes, so
  menus and cutscenes keep their normal speed instead of speeding up.

Supported releases: Portable Ops US (ULUS10202), EU (ULES00645), JP (ULJM05193).
The plugin reads the disc ID from `disc0:/PSP_GAME/PARAM.SFO` and selects the
right engine addresses at runtime, so one PRX handles all three regions.

## Install

Download the release zip and extract it into the PPSSPP memory stick root (the
folder containing `PSP/SYSTEM/`). The zip contains:

```text
PSP/
  PLUGINS/
    PortableOpsPPSSPP/
      portable_ops_ppsspp.prx
      plugin.ini
      config.ini
  Cheats/
    ULUS10202.ini  ULES00645.ini  ULJM05193.ini
    ULUS10290.ini  ULES01003.ini  ULJM05261.ini
README.md
LICENSE
```

Then in PPSSPP:

1. **Settings → System → Enable plugins** and **Enable cheats**.
2. **Settings → Controls** — map the right stick to **RightAn.** for the
   camera. Do not also map it to face buttons.
3. Start the game. The log should show
   `Loaded plugin: 'portable_ops_ppsspp.prx'` followed by the
   `PortableOpsPPSSPP:` patch lines (region, config, controls, pad update,
   call_procedure, logo update).
4. For 30/60 FPS, open the in-game pause menu → **Cheats**, and enable only
   **60FPS v3 [Ingame only]** or **30FPS v4** for the running game. Do not
   enable both. Alternatively change that line's `_C0` to `_C1` in
   `PSP/Cheats/<GAMEID>.ini` before starting the game.

## Options (`config.ini`)

Each mod feature has its own switch in
`PSP/PLUGINS/PortableOpsPPSSPP/config.ini`:

```ini
[PortableOps]
right_stick_camera = 1
analog_stalking = 1
quick_equip = 1
skip_logos = 1
skip_opening_movie = 1
```

`1` enables a feature and `0` disables it. The defaults shown above are used
if the file or a key is missing. Restart the game after changing a value.

## What is not in the plugin

A PPSSPP plugin is a PSP PRX running inside the emulated PSP. It can patch
game code and input, but it cannot add emulator or kernel features. Native
port features that remain PPSSPP/core or asset features:

- frame interpolation and renderer controls (PPSSPP has widescreen hacks,
  rendering resolution, MSAA, anisotropic filtering, texture packs and the
  bundled `psp_color` post-processing shader);
- difficulty override and camera coast/speed/invert/follow settings;
- Fulton recovery and crouchwalking asset conversion;
- virtual access points, GPS, local Cyber-Survival, language/voice-disc
  swapping, save importing, other-game saves, Discord status and audio mix.

## Build

Requires PSPDEV (`psp-gcc`, `psp-prxgen` and the PSP SDK libraries):

```sh
export PSPDEV="$HOME/pspdev"
export PATH="$PSPDEV/bin:$PATH"
./build.sh
```

`build.sh` compiles `plugin/portable_ops_ppsspp.prx` and stages
`dist/PortableOpsPPSSPP/` plus `dist/PortableOpsPPSSPP.zip`. The zip contains
the `PSP/` tree at its root, ready to extract into a memory stick.

## GitHub Actions

`.github/workflows/build.yml` installs the official PSPDEV toolchain, runs
`build.sh`, uploads `PortableOpsPPSSPP.zip` as a workflow artifact on every
push, and attaches it to a GitHub Release when a tag starting with `v` is
pushed.

## Status

The combined plugin builds with PSPDEV and is boot-tested with PPSSPP 2.0 on
Windows x64 using Portable Ops US: the single PRX loads, detects the region,
reads the options, installs the camera/input, pad-update, call_procedure and
logo-update hooks, skips logo screens and the opening movie, and reaches the
title menu without a crash. The options file has also been tested with
features disabled to confirm those hooks are skipped. Gameplay behavior
(camera in play, stalking, quick equip and the 60 FPS patches) has not been
automated-tested here and targets the same game code as the native port's
documented hooks.

## Credits and license

- Right-stick camera derived from [Remastered Controls](https://github.com/TheOfficialFloW/RemasteredControls)
  by TheFloW (GPLv3) and its [PPSSPP port](https://github.com/Kethen/RemasteredControls_MGS_PPSSPP)
  by Kethen (GPLv3).
- Quick equip and startup skip port the hooks from Portable Ops Native
  (MIT, Copyright (c) 2026 Portable Ops Native contributors).
- 30/60 FPS CwCheat codes collected from the PPSSPP community (Kabuto_Kun,
  Nitro792 and others) and the Portable Ops performance guide.
- PPSSPP plugin format documented by [PPSSPP](https://www.ppsspp.org/docs/reference/plugins/).

This repository is licensed under the GNU General Public License v3.0 or
later; see `LICENSE`.
