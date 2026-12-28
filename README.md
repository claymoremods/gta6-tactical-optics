# gta6-tactical-optics

A standalone **ViceHook + ModMenu (Kerosene ABI)** add-on for GTA VI single-player adding toggleable **Night Vision** and **Thermal** optic overlays with a live contact rangefinder.

> **No game files included.** This repository contains only original C++ source code.

## Features
- Press **`F8`** (or ModMenu → **Tactical Optics**) to cycle:
  - **Off**
  - **Night Vision** — tactical green wash, subtle vignette, center reticle cross, and live `NVG | N IN 120M | NEAREST XM` readout.
  - **Thermal** — cool indigo wash with amber center reticle and live contact rangefinder.
- Zero game-file modifications; single `.asi` plugin.

## Install
1. Drop `TacticalOptics.asi` into your `mods\` folder (requires ViceHook + ModMenu).
2. Remove by deleting `TacticalOptics.asi`.

## Build (Windows, MSVC x64)
Set `MENU` to your `menu-src` folder (containing `include\kerosene_addon.h` and `sdk\vicehook\`) and run:
```bat
build.bat
```

## License
MIT
