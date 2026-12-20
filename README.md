# VitaShell OS: PlayStation Edition

A PS5-inspired dashboard prototype for the PS Vita OLED (PCH-1000), firmware 3.65 Enso.

> **Current status:** standalone homebrew dashboard. This is not yet a SceShell replacement or taiHEN plugin.
> **Safety:** it does not patch or replace Sony system modules and does not write to `vs0:`, `vd0:`, or system binaries.

## Current features

- 960×544 Vita dashboard layout.
- Featured title panel and six-card scrolling viewport.
- Read-only scan of `ux0:app/` for installed title folders, up to 64 entries.
- Bounds-checked extraction of the `TITLE` string from `sce_sys/param.sfo`.
- Title ID fallback when metadata is missing or malformed.
- D-pad navigation, live clock, battery percentage and visual quick panel.

Title launching now uses the documented AppMgr URI interface. It has not yet been tested on the target Vita. LiveArea artwork extraction, library refresh, touch navigation and shell integration are not implemented yet. The scanner and UI have not yet been compiled or tested on hardware.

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
4. Check that installed titles appear and D-pad navigation works.
5. Test clock, battery, quick panel and suspend/resume.
6. Exit through the normal system interface.

Do not add this prototype to `ur0:tai/config.txt`. It is not a shell plugin.

## Controls

| Input | Action |
|---|---|
| D-pad left/right | Move between installed titles |
| Cross | Select current title (launch not implemented) |
| Triangle | Open / close quick panel |
| Circle | Close quick panel |
| Start | Toggle quick panel |

## Safety rules

- No direct writes to system partitions or Sony module binaries.
- No blind firmware offsets or hard-coded shell patch addresses.
- Keep stock LiveArea recoverable throughout development.
- Validate each system interface on the exact firmware before integration.

See [docs/ROADMAP.md](docs/ROADMAP.md) and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
