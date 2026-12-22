# VitaShell OS: PlayStation Edition

A PS5-inspired dashboard prototype for the PS Vita OLED (PCH-1000), firmware 3.65 Enso.

> **Current status:** standalone homebrew dashboard, successfully launched and visually validated on a PCH-1000. D-pad navigation and front touchscreen selection have been confirmed working on-device. This is not yet a SceShell replacement or taiHEN plugin.
> **Safety:** it does not patch or replace Sony system modules and does not write to `vs0:`, `vd0:`, or system binaries.

## Current features

- PS5-inspired top navigation: Games, Store, Friends, Media, Account and System.
- Dedicated Settings cog in the upper-right corner.
- Dynamic installed-title carousel and featured hero using each title's installed LiveArea artwork and icon assets.
- Store integration is being redesigned to consume PSVitaAlive's public catalog directly inside VitaShell OS. The separate PSVitaAlive app is no longer launched by the Store. Native catalog, cache and refresh code is in progress; downloads and installation are not implemented yet. Friends presence/messaging and trophy synchronization are not connected yet.

- 960×544 dashboard layout with a featured-title panel.
- Six-card scrolling viewport for up to 64 discovered titles.
- Read-only scan of `ux0:app/` and bounds-checked extraction of `TITLE` from `sce_sys/param.sfo`.
- Title ID fallback when metadata is missing or malformed.
- Loads installed game icons from app `sce_sys` or appmeta locations, with multiple path fallbacks.
- Uses installed LiveArea `bg0.png` artwork (or `pic0.png`) in the featured game panel when available.
- D-pad navigation plus front touchscreen selection and featured-title launch request.
- Live clock, battery percentage and visual quick panel.
- Six-section navigation using L/R shoulder buttons and touchscreen header selection.
- Homebrew collection populated from an explicit title-ID allowlist, with D-pad navigation and AppMgr launch requests; no unreliable title-ID guessing.
- Read-only Media Center browser for supported music, video and picture files in the standard `ux0:` media folders.
- Title launch requests through the documented AppMgr URI interface, with visible error reporting.

## Dashboard redesign status

The current redesign adds dedicated Store, Friends and Account/Trophies views and moves Media to its own top-level tab. The native Store is planned to consume PSVitaAlive's public JSON catalog endpoints while keeping VitaShell OS's own UI, cache, downloader and installer. The Store does not launch the separate PSVitaAlive app. Native catalog integration is in progress; downloads and installation remain future work. Friends and Account pages are intentionally empty-state scaffolds until compatible services and verified Vita trophy APIs are established. PSVitaAlive is MIT-licensed; see https://github.com/VegettoSan/PSVitaAlive.

The selected-game hero continues to load the installed title's LiveArea background artwork when available, with its installed icon used as the title tile. Launch requests still use the existing AppMgr URI path. A fully animated launch handoff and guaranteed return-to-dashboard behavior require device validation and are not claimed as complete.

## Hardware validation

The first successful VPK was installed and launched from the normal LiveArea bubble on the target PS Vita OLED PCH-1000 running firmware 3.65 Enso.

Confirmed on-device:
- The application launches and renders its dashboard at native Vita resolution.
- Installed-title content appears in the dashboard.
- D-pad navigation works.
- Front touchscreen selection works.

Still to validate separately:
- Launching a selected game and returning to the dashboard.
- Quick-panel behavior under extended use.
- Suspend/resume and longer-session stability.
- Behavior with large libraries and missing or unusual title metadata.

## Build prerequisites

- VitaSDK installed and `VITASDK` exported.
- CMake and Make.
- Vita2D and VitaSDK modules available in the toolchain.

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
cmake --build build --parallel
```

Expected package: `vitashell-os.vpk`.

## Store catalog on firmware 3.65

The catalog refresh uses HTTPS with certificate checks on. Firmware 3.65 needs a TLS 1.2 add-on such as [iTLS-Enso](https://github.com/SKGleba/iTLS-Enso). If a refresh fails, the Store page shows the failing step and error code.

To test the Store without a refresh, copy PSVitaAlive's [`catalog.json`](https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog.json) to `ux0:data/vitashell-os/catalog.json` before starting the app.

## Homebrew collection

The Homebrew section intentionally uses a manual allowlist instead of guessing from title IDs or generic PARAM.SFO categories. Those metadata fields describe application/content types, not a guaranteed homebrew-versus-retail distinction.

Create the folder `ux0:data/vitashell-os/` and a UTF-8 text file named `homebrew.txt`. Add one installed title ID per line, for example:

```text
# My homebrew apps
VITXXXXXX
MLCL00001
```

Only IDs that also exist in the installed `ux0:app/` scan are shown. The app reads this file only; it does not install, modify, or delete titles. Changes are picked up when the dashboard starts.

## Media Center

The Media section performs a read-only, non-recursive scan of these folders:

- `ux0:music/`: MP3, M4A, AAC, WAV, OGG and FLAC
- `ux0:video/`: MP4, M4V, AVI, MOV, MPG and MPEG
- `ux0:picture/`: JPG, JPEG, PNG, BMP and GIF

Use Left/Right to switch media type, Up/Down to select a file, and Cross to show or hide its full path. Touchscreen tabs and file rows are also selectable. This milestone browses file names and paths only; playback and image decoding are not yet implemented.

## Install and test

1. Build the VPK on a VitaSDK-equipped host.
2. Copy it to the Vita and install it with VitaShell.
3. Launch it from its normal LiveArea bubble.
4. Check installed titles and icons, D-pad navigation and touchscreen selection.
5. Test Cross launch, return-to-dashboard, quick panel and suspend/resume.
6. Exit through the normal system interface.

Do not add this prototype to `ur0:tai/config.txt`. It is not a shell plugin.

## Controls

| Input | Action |
|---|---|
| D-pad left/right | Move between installed titles (Games section) |
| D-pad up/down | Move through the Homebrew collection or Media list |
| D-pad left/right | Switch Media Center type (Music / Video / Pictures) |
| L / R shoulder buttons | Switch dashboard sections |
| Touchscreen | Select a section or game card |
| Cross | Launch selected game or allowlisted homebrew title; show selected media path |
| Triangle | Open / close quick panel |
| Circle | Close quick panel |
| Start | Toggle quick panel |

## Safety rules

- No direct writes to system partitions or Sony module binaries.
- No blind firmware offsets or hard-coded shell patch addresses.
- Keep stock LiveArea recoverable throughout development.
- Validate each system interface on the exact firmware before integration.

See [docs/ROADMAP.md](docs/ROADMAP.md), [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), and [docs/SHELL_INTEGRATION_RESEARCH.md](docs/SHELL_INTEGRATION_RESEARCH.md) for the staged SceShell plan.
