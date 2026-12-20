# Architecture

## Current prototype
src/main.c is a standalone Vita homebrew application using Vita2D. It draws
the dashboard and reads controller, RTC and battery state.

src/content/library.c performs a bounded, read-only scan of `ux0:app/`.
It accepts directory names that look like Vita Title IDs, reads only each
candidate's `sce_sys/param.sfo`, and extracts the `TITLE` string using
bounds-checked parsing. The current UI displays a six-card viewport over the discovered title list (up to 64 entries). It loads icon textures when available. It does
not enumerate through undocumented AppMgr internals and does not modify any
installed files.

The application deliberately does not attempt to impersonate or replace
SceShell. Launching uses the documented `sceAppMgrLaunchAppByUri` interface with a
`psgm:play?titleid=<TITLE_ID>` URI. The call is integrated but remains
hardware-unvalidated on the target firmware. Launch errors are surfaced in
the footer. Successful app switching and return/resume behavior still require
testing.

## Planned modules
- ui/: dashboard composition, cards, quick panel, transitions
- input/: controller and touchscreen input abstraction
- content/: installed-title enumeration and metadata
- artwork/: image decoding, scaling and cache
- platform/: battery, clock, power and system integration
- launcher/: validated title-launch requests
- shell_plugin/: separate future taiHEN module, only after interface research

## Trust boundaries
Treat title metadata and artwork as untrusted input. Bound all file access to
expected Vita storage locations. Shell-level hooks, if ever added, must be
isolated from the dashboard process and have a documented disable path.
