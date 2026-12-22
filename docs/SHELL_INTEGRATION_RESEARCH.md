# Shell integration research: PS Vita 3.65 Enso

## Goal

VitaShell OS is intended to become the home-screen experience, not merely a
bubble-launched dashboard. The safe route is to prototype an alternate home
surface inside the existing SceShell process while leaving Sony's application
manager, LiveArea lifecycle, notifications, app switcher and recovery paths
available. Replacing Sony system binaries is not an early-stage strategy.

## Reference implementation reviewed

`originalflava/psp2xmb` is a useful public reference for a taiHEN plugin that
renders a PS3-style XMB inside SceShell. Its README describes an architecture
that keeps Sony's system services running underneath the custom home surface.
It reports testing on a PS Vita 2000 Slim with firmware 3.65 Enso; it does not
establish compatibility with this project's PCH-1000 OLED target.

The public source describes this broad integration sequence:

1. Load a user plugin under taiHEN's `*main` group.
2. Wait for SceShell's UI framework to be ready.
3. Bind to ScePaf only after it is available.
4. Observe SceShell's own page-open/page-close lifecycle.
5. Attach the custom home UI to the appropriate home-page lifecycle.
6. Preserve Sony-owned quick menu, app switcher, LiveAreas, notifications and
   application behavior.

This is an architectural reference, not code to copy. No source files,
firmware offsets, import NIDs, widget layouts or binary patches from that
project are imported into this repository.

## Risks identified in the reference

- It warns that hooking shared ScePaf exports caused crashes in other apps.
- It reports SceLibPvf font hooks crashing Settings and Friends.
- It documents crashes associated with retaining LiveArea bubble textures.
- It uses a boot guard and a documented L-button plugin-skip recovery path.
- Its plugin is designed around a very small SceShell memory budget.

These are project-specific observations, not proof that every similar hook
will fail. They are strong reasons to avoid shared-module hooks, unbounded
texture retention, unmeasured allocations and boot-time UI work.

## Proposed integration stages

### Shell M0: evidence collection

- Keep the standalone Vita2D dashboard as the visual sandbox.
- Create a separate, opt-in, no-op taiHEN plugin only after its build is
  independently validated.
- Log module readiness and SceShell page lifecycle events without dereferencing
  arbitrary SceShell pointers.
- Do not alter rendering, input ownership, app launching or page visibility.
- Keep the plugin disabled by default in the user's taiHEN configuration.

### Shell M1: OLED compatibility

- Confirm exact PCH-1000 / 3.65 Enso behavior.
- Measure plugin memory, load time and boot impact.
- Verify repeated home-page open/close, LiveArea entry/exit, app switching,
  notifications, quick menu, sleep/wake and cold reboot.
- Verify the recovery procedure before any UI hook is enabled.

### Shell M2: alternate home surface

- Render only inside the identified home-page lifecycle.
- Do not replace SceShell, disable AppMgr, or suppress Sony-owned pages.
- Preserve the native PS button and quick-menu behavior.
- Add explicit enable/disable and crash-loop protection.
- Keep all custom UI assets and state outside system partitions.

### Shell M3: deeper shell replacement feasibility

Only after M2 is stable should we evaluate whether a more complete shell
replacement is possible without breaking app lifecycle, notifications,
suspend/resume, power dialogs or recovery.

## Current project status

The current repository has a standalone Vita2D dashboard with installed-title
discovery, optional icon loading and a documented AppMgr URI launch request.
It is not a taiHEN plugin and does not currently run inside SceShell.

### Implemented: isolated Shell M0 build target

The repository now contains `shell-plugin/`, a separate taiHEN user-plugin
target named `vitashell-shell-observer.skprx`. Its module start/stop routines
are deliberately inert: no SceShell imports, hooks, pointer inspection,
rendering, input interception, or lifecycle changes. CI builds it separately
from the standalone VPK and publishes it as a distinct artifact.

This is only a load-path/build milestone. It does not hide LiveArea, skip the
LiveArea transition, or replace the home page. Do not enable it at boot until
the inert module has been manually tested on the target PCH-1000 / 3.65 Enso
device with a recovery path verified.

No SceShell hooks, kernel probes, firmware offsets or taiHEN configuration
changes have been added to this project.
