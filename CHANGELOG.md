# Changelog

All notable changes to this project are documented here.

## [1.0.0] - 2026-12-23

### Added

- A single PPSSPP PRX (`portable_ops_ppsspp.prx`) for *Metal Gear Solid:
  Portable Ops* USA, Europe and Japan, with runtime disc-region detection.
- Right-stick camera, analog stalking, D-pad quick equip and startup skip.
- `config.ini` switches for each mod feature: `right_stick_camera`,
  `analog_stalking`, `quick_equip`, `skip_logos` and `skip_opening_movie`.
- 30 FPS and in-game-only 60 FPS CwCheat files for *Portable Ops* and
  *Portable Ops Plus* (USA, Europe and Japan).
- `build.sh` packaging a single ready-to-extract `PortableOpsPPSSPP.zip`.
- GitHub Actions workflows for CI builds and tagged GitHub Releases with the
  built zip attached as the release asset.
