# VitaShell OS Shell Observer

This is a separate, opt-in taiHEN user-plugin build target for the PS Vita
3.65 Enso research device.

## Milestone M0: load-path validation only

The current plugin is intentionally inert. It has no SceShell imports or
hooks, does not inspect process memory, does not render, and does not take
input ownership. A successful build only proves that the module can be
compiled and packaged. It does not prove that it loads on hardware.

## Build

```sh
cmake -S shell-plugin -B build-shell-plugin \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
cmake --build build-shell-plugin --parallel
```

Expected output: `build-shell-plugin/vitashell-shell-observer.skprx`.

## Hardware load test

Do not add this plugin to taiHEN configuration automatically. First copy it
manually to a user-writable location such as `ur0:tai/`, back up the current
taiHEN configuration, and add only this plugin under `*main` for a controlled
test. Keep a known-good recovery path and be prepared to remove the single
plugin line from the configuration if boot behavior changes.

The module currently has no visible behavior. Confirm only that the device
boots normally, SceShell remains usable, and the plugin does not cause a
crash/reboot loop. Remove the line after the test if there is any instability.

## Next gate

Do not add page lifecycle observation or rendering until the inert module has
been tested on the target PCH-1000 / 3.65 Enso hardware. The next milestone
will require verified module readiness and lifecycle interfaces for this exact
firmware, plus a tested plugin-skip recovery procedure.
