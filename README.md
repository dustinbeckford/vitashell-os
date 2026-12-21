# VitaShell OS: PlayStation Edition

A PS5-inspired dashboard prototype for the PS Vita OLED (PCH-1000), firmware 3.65 Enso.

> **Current status:** standalone homebrew dashboard. This is not yet a SceShell replacement or taiHEN plugin.
> **Safety:** it does not patch or replace Sony system modules and does not write to `vs0:`, `vd0:`, or system binaries.

## Current features

- 960×544 dashboard layout with a featured-title panel.
- Six-card scrolling viewport for up to 64 discovered titles.
- Read-only scan of `ux0:app/` and bounds-checked extraction of `TITLE` from `sce_sys/param.sfo`.
- Title ID fallback when metadata is missing or malformed.
- Loads installed `icon0.png` from `ux0:appmeta/<TITLE_ID>/` or the app's `sce_sys/` directory when available.
- D-pad navigation plus front touchscreen selection and featured-title launch.
- Live clock, battery percentage and visual quick panel.
- Title launch requests through the documented AppMgr URI interface, with visible error reporting.

The title scanner and launcher have not yet been compiled or tested on hardware. Landscape LiveArea artwork, library refresh and shell integration are not implemented yet. Touch input is implemented but awaits device validation.

## Build prerequisites

- VitaSDK installed and `VITASDK` exported.
- CMake and Make.
- Vita2D and VitaSDK modules available in the toolchain.

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
cmake --build build --parallel
```

Expected package: `vitashell-os.vpk`.

## Install and test

1. Build the VPK on a VitaSDK-equipped host.
2. Copy it to the Vita and install it with VitaShell.
3. Launch it from its normal LiveArea bubble.
4. Check that installed titles and icons appear and D-pad navigation works.
5. Test Cross launch, return-to-dashboard, clock, battery, quick panel and suspend/resume.
6. Exit through the normal system interface.

Do not add this prototype to `ur0:tai/config.txt`. It is not a shell plugin.

## Controls

| Input | Action |
|---|---|
| D-pad left/right | Move between installed titles |
| Cross | Launch selected title |
| Triangle | Open / close quick panel |
| Circle | Close quick panel |
| Start | Toggle quick panel |

## Safety rules

- No direct writes to system partitions or Sony module binaries.
- No blind firmware offsets or hard-coded shell patch addresses.
- Keep stock LiveArea recoverable throughout development.
- Validate each system interface on the exact firmware before integration.

See [docs/ROADMAP.md](docs/ROADMAP.md), [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), and [docs/SHELL_INTEGRATION_RESEARCH.md](docs/SHELL_INTEGRATION_RESEARCH.md) for the staged SceShell plan.
