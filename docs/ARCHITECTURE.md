# Architecture

## Current prototype

`src/main.c` is a standalone Vita homebrew application using Vita2D. It
renders the dashboard, reads controller / front-touch / RTC / battery state,
draws available installed-title icons, and issues launch requests for the
selected title. Front touch uses the Vita user touch API in polling mode and
converts the 1920×1088 touch coordinate space to the 960×544 display. A tap on
a visible game card selects it; a tap on the featured panel requests launch.
Touch sampling is enabled only for the front panel.

The top navigation now has six selectable categories. L/R shoulder buttons cycle between categories, and tapping a category label selects it. Games remains the only fully implemented content page; the other five render explicit preview states rather than pretending their underlying managers exist.

The dashboard has been installed and launched on a PS Vita OLED PCH-1000
running firmware 3.65 Enso. Dashboard rendering, installed-title display,
D-pad navigation and front touchscreen selection have been confirmed on the
physical device. Selected-title launch behavior, return flow, suspend/resume
and extended stability remain separate validation tasks.

`src/content/library.c` performs a bounded, read-only scan of `ux0:app/`.
It accepts directory names that match the expected Title ID character pattern,
reads only each candidate's `sce_sys/param.sfo`, and extracts the `TITLE`
string with bounds-checked parsing. The current limit is 64 titles, displayed
through a six-card scrolling viewport.

The Media page uses a separate read-only scanner in `src/content/media.c`.
It lists supported file extensions from the top level of `ux0:music/`,
`ux0:video/` and `ux0:picture/`, with a bounded 64-entry result set.
It does not recurse into folders or modify files. The current UI supports
type switching, list selection and displaying the selected path. Playback
and image decoding are intentionally not claimed by this milestone.

The Homebrew page is intentionally populated from an explicit allowlist at
`ux0:data/vitashell-os/homebrew.txt`. Each non-comment line contains one
installed Title ID. The scanner intersects those IDs with the bounded installed
library scan, ignores malformed IDs and duplicates, and never guesses that an
app is homebrew based on its ID prefix or generic PARAM.SFO category. The file
is opened read-only; it does not install, alter, or remove applications.


Icon lookup checks the installed app's `sce_sys/icon0.png`, then appmeta
`icon0.png` and appmeta `sce_sys/icon0.png`. Featured-art lookup prefers
LiveArea `bg0.png` from appmeta/app locations, then falls back to `pic0.png`.
Only the selected title's landscape texture is held as the featured image;
it is replaced when selection changes. The image is aspect-fitted in the hero
region to avoid stretching unusual source dimensions. This is a one-item
featured-image cache, not yet a full thumbnail cache. Missing or unreadable art falls back
to the dashboard's generated color tile. PNG textures are treated as optional
and untrusted.

Launching uses the `sceAppMgrLaunchAppByUri` interface with a
`psgm:play?titleid=<TITLE_ID>` URI and the direct-launch flag. The call is
integrated, but successful game launch, app switching, suspend/resume,
and return behavior remain unverified on the target device.

## Not yet implemented

- Landscape LiveArea background art and texture cache.
- Library refresh and metadata change detection.
- Richer input abstraction and touch gesture support.
- PS button, system notifications, quick-menu integration and shell lifecycle.
- taiHEN shell plugin or any replacement of SceShell.

## Planned modules

- `ui/`: dashboard composition, cards, quick panel, transitions
- `input/`: controller and touchscreen input abstraction
- `content/`: installed-title enumeration and metadata
- `artwork/`: image decoding, scaling and cache
- `platform/`: battery, clock, power and system integration
- `launcher/`: validated title-launch requests
- `shell_plugin/`: separate future taiHEN module, only after interface research

## Trust boundaries

Treat title metadata and artwork as untrusted input. Bound all file access to
expected Vita storage locations. Shell-level hooks, if ever added, must be
isolated from the dashboard process and have a documented disable path.
