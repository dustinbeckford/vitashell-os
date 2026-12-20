# Architecture

## Current prototype
src/main.c is a standalone Vita homebrew application using Vita2D. It draws
the dashboard and reads controller, RTC and battery state. It deliberately
does not attempt to impersonate or replace SceShell.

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
