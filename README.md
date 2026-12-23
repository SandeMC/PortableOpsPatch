# Portable Ops Patch

A single PPSSPP plugin for *Metal Gear Solid: Portable Ops* that adds right-stick camera control, analog stalking, D-pad quick equip and startup
skip. The release also includes optional 30 FPS and in-game-only 60 FPS cheat files for *Portable Ops* and *Portable Ops Plus*.

This project contains no game data. Use it with your own legally obtained copy
of the game.

## Features

- **Right-stick camera** - the second analog stick turns the game's camera and aims in first person.
- **Analog stalking** - a small movement-stick tilt stalks without holding Triangle.
- **Quick equip** - the D-pad selects one of the four inventory slots without opening the item wheel. While holding a direction, L drops that slot's item and R sends it to base with a soldier who can deliver. The D-pad no longer turns the camera.
- **Skip startup** - skips the logo screens and the opening movie.
- **FPS cheats** - 30 FPS and in-game-only 60 FPS CwCheat codes for *Portable Ops* and *Portable Ops Plus*.

## Supported games

Only ULUS10202, ULES00645 and ULJM05193 are compatible. The FPS cheat files are per-game because PPSSPP loads cheats by disc ID.

## Installation

1. Download `PortableOpsPatch.zip` from the GitHub Releases page.
2. Extract the zip into the PPSSPP memory stick root - the folder that contains `PSP/SYSTEM/`. The zip contains:

   ```text
   PSP/
     PLUGINS/
       PortableOpsPatch/
         portable_ops_patch.prx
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

3. In PPSSPP, open **Settings -> System** and enable **Enable plugins**. Enable **Enable cheats** as well if you want the FPS cheat files.
4. Open **Settings -> Controls** and map the **right analog stick** in Advanced PPSSPP controls.
5. Start the game.

## Options (`config.ini`)

Each plugin feature has its own switch in `PSP/PLUGINS/PortableOpsPatch/config.ini`:

```ini
[PortableOps]
right_stick_camera = 1
analog_stalking = 1
quick_equip = 1
skip_logos = 1
skip_opening_movie = 1
```

Use `0` to disable a feature. Missing files and missing keys fall back to the defaults shown above. The plugin reads the file when the game starts; restart
the game after changing a value. Disabled features do not install their hooks.

## Troubleshooting

- **Plugin does not load:** confirm the file is at `PSP/PLUGINS/PortableOpsPatch/portable_ops_patch.prx` next to `plugin.ini` and `config.ini`, and that **Enable plugins** is on in PPSSPP.
- **Right stick does nothing:** map it in PPSSPP's Advanced controls settings and check that `right_stick_camera` is `1`.
- **Cheats are not listed:** confirm **Enable cheats** is on and that the cheat file matches the game's disc ID.
- **A feature causes trouble:** set its key to `0` in `config.ini` and restart the game. Set all five keys to `0` to leave the game unmodified while keeping the plugin installed.

## Build

Building requires PSPDEV (`psp-gcc`, `psp-prxgen` and the PSP SDK libraries)
and `zip`:

```sh
export PSPDEV="$HOME/pspdev"
export PATH="$PSPDEV/bin:$PATH"
./build.sh
```

`build.sh` compiles `plugin/portable_ops_patch.prx`, stages
`dist/PortableOpsPatch/`, and creates `dist/PortableOpsPatch.zip`. The zip
has the `PSP/` tree at its root, ready to extract into a memory stick.

## Credits and license

This project is licensed under the GNU General Public License v3.0 or later;
see [LICENSE](LICENSE). Third-party acknowledgements and the MIT notice for Portable Ops Native are in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

- Right-stick camera work is derived from [Remastered Controls](https://github.com/TheOfficialFloW/RemasteredControls) by TheFloW (GPLv3) and its [PPSSPP port](https://github.com/Kethen/RemasteredControls_MGS_PPSSPP) by Kethen (GPLv3).
- Quick equip and startup skip port the game-code hooks from Portable Ops Native (MIT, Copyright (c) 2026 Portable Ops Native contributors).
- FPS CwCheat codes were collected from the PPSSPP community (including Kabuto_Kun and Nitro792).
- The PPSSPP plugin format is documented in the [PPSSPP reference](https://www.ppsspp.org/docs/reference/plugins/).
