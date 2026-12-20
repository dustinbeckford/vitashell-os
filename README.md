# VitaShell OS: PlayStation Edition

A native PS Vita dashboard prototype inspired by the PS5 home experience.

> Status: visual/application prototype, not a replacement for SceShell.
> Target: PS Vita OLED (PCH-1000), firmware 3.65 Enso.
> Safety: runs as a normal homebrew application. It does not patch, replace, or write to Sony system modules and does not install a taiHEN plugin.

## Prototype features
- 960×544 dashboard layout designed for the Vita OLED.
- Featured game panel and horizontally selectable game cards.
- D-pad / left-stick navigation.
- Live clock and battery percentage.
- Quick panel with visual-only prototype controls.
- Modular rendering and input code for incremental expansion.

The current game list is sample data. Real installed-title discovery and launching will be added after validating Vita application-manager interfaces on hardware.

## Build prerequisites
- VitaSDK installed and VITASDK exported.
- CMake and Make.
- Vita2D and VitaSDK modules available in the toolchain.

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
cmake --build build --parallel
```

Generated VPK: `vitashell-os.vpk`.

## Install and test
1. Copy the VPK to the Vita.
2. Install it with VitaShell.
3. Launch VitaShell OS from its normal LiveArea bubble.
4. Test navigation, rendering, clock/battery and suspend/resume.
5. Confirm installed titles appear from `ux0:app/`.
6. Exit through the normal system interface.

Do not add this prototype to `ur0:tai/config.txt`. It is not a shell plugin.

## Controls
| Input | Action |
|---|---|
| D-pad / left stick | Move between cards |
| Cross | Select current card (launch not implemented) |
| Triangle | Open / close quick panel |
| Circle | Close quick panel |
| Start | Toggle quick panel |

## Safety rules
- No direct writes to `vs0:`, `vd0:`, or system module binaries.
- No blind firmware offsets or hard-coded shell patch addresses.
- Keep the stock shell available as the recovery environment.
- Validate each system interface on the exact firmware before integration.

See [docs/ROADMAP.md](docs/ROADMAP.md) and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
