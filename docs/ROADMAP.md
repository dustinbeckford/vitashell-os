# Technical roadmap

## Stage 0: safe application prototype
- [x] VitaSDK project skeleton
- [x] 960×544 dashboard layout
- [x] D-pad navigation
- [x] Front touchscreen tap selection and featured-title launch request
- [x] Clock and battery indicator
- [x] Quick panel visual prototype
- [x] Build VPK through GitHub Actions
- [x] Install and launch on PS Vita OLED PCH-1000 / firmware 3.65 Enso
- [x] Confirm dashboard rendering, installed-title display, D-pad navigation and touchscreen selection on-device

## Stage 1: real content
- [x] Redesign top navigation around Games, Store, Friends, Media, Account and System.
- [x] Add upper-right Settings cog entry point.
- [x] Add Store page scaffold and surface the existing allowlisted homebrew collection.
- [x] Add Friends page empty state without inventing online presence.
- [x] Add Account/Trophies page empty state without inventing trophy data.
- [x] Connect Store tab to the separate PSVitaAlive app (`PSVAS1178`) through AppMgr (temporary fallback).
- [ ] Validate PSVitaAlive installation detection and launch/return behavior on PCH-1000 / 3.65 Enso.
- [ ] Integrate a verified trophy data source and per-game trophy views.
- [ ] Implement friends identity, presence and messaging through a compatible service.
- [ ] Add a polished animated launch handoff and validate return-to-dashboard on hardware.
- [x] Read-only scan of `ux0:app/` for installed title folders
- [x] Bounds-checked extraction of `TITLE` from `sce_sys/param.sfo`
- [x] Six-card scrolling viewport for up to 64 discovered titles
- [x] Resolve and display installed `icon0.png` artwork when available
- [x] Add title-ID launch request through documented AppMgr URI interface
- [x] Display launch errors returned by AppMgr
- [ ] Validate launching a selected title and returning to the dashboard on PCH-1000 / 3.65 Enso
- [ ] Validate quick-panel behavior under extended use
- [ ] Validate suspend/resume and longer-session stability
- [ ] Test large libraries, missing metadata and unusual title entries
- [x] Add six-section dashboard navigation and category preview routing
- [x] Implement Homebrew collection from a user-maintained title-ID allowlist, with D-pad selection and launch requests
- [x] Implement read-only Media Center browser for music, video and picture folders
- [ ] Add media playback and image viewing after validating supported Vita media APIs
- [ ] Implement Plugins and System section content
- [x] Add Theme Studio with three built-in dashboard palettes and controller/touch selection
- [ ] Add manual/automatic library refresh (including Homebrew allowlist reload)
- [x] Resolve landscape LiveArea `bg0.png` / `pic0.png` artwork for the featured title
- [x] Keep featured artwork aspect ratio and replace the prior texture on selection change
- [ ] Validate artwork rendering and memory behavior on PCH-1000 with varied title assets
- [ ] Add a broader bounded artwork cache for library thumbnails

## Stage 1B: native PSVitaAlive catalog integration

- [x] Confirm upstream public catalog endpoints and catalog file names.
- [x] Inspect current compact V2 Homebrew record schema and key mapping.
- [x] Review upstream client architecture: catalog cache, parser, image cache, download queue and installer are separate subsystems.
- [x] Review upstream software and catalog licensing boundaries.
- [x] Identify the R2-hosted download restriction: request written permission before using PSVitaAlive R2 URLs in VitaShell OS.
- [ ] Add a bounded, asynchronous HTTP catalog fetcher with timeout, size cap and validated local cache.
- [ ] Add a low-memory JSON parser for compact V2 Homebrew catalog records, with V1 compatibility only if justified by an upstream snapshot.
- [ ] Add search, categories, sorting and product details using catalog metadata.
- [ ] Add on-demand artwork downloads with bounded cache and safe image validation.
- [ ] Implement download queue with cancellation, retry and partial-file cleanup.
- [ ] Implement VPK promotion and ZIP extraction with free-space preflight and path traversal protection.
- [ ] Add update checks using upstream version metadata.
- [ ] Verify download-source permissions per item; do not assume catalog listing grants redistribution rights.
- [ ] Obtain written permission before using downloads.vegettosandev.com / PSVitaAlive R2-hosted resources.
- [ ] Test memory, TLS, cache recovery, downloads and installation on PCH-1000 / 3.65 Enso.

## Stage 1A: hardware validation still required
- [ ] On PCH-1000 / 3.65 Enso, launch a known-safe installed title from Games.
- [ ] Confirm the dashboard process is suspended/closed as expected and the title reaches its normal LiveArea/game flow.
- [ ] Exit the title using the normal PS button / LiveArea path and confirm the dashboard returns or can be relaunched without a crash.
- [ ] Repeat with an allowlisted homebrew title.
- [ ] Record title IDs, AppMgr return code, observed transitions and any crash/reboot behavior.
- [ ] Do not mark launch/return validated from a successful build alone.

## Stage 2: system integration research
- [ ] Build an opt-in no-op taiHEN plugin for lifecycle observation only
- [ ] Map SceShell page lifecycle without arbitrary pointer dereferences
- [ ] Map SceShell plugin load order and module dependencies
- [ ] Compare psp2xmb and VitaOS plugin approaches
- [ ] Identify supported interfaces for PS-button and quick-menu events
- [ ] Validate OLED PCH-1000 behavior
- [ ] Keep experiments opt-in and reversible

## Stage 3: shell-level feasibility
- [ ] Prototype shell integration without replacing system binaries
- [ ] Test app switching, suspend/resume, notifications and system dialogs
- [ ] Add watchdog / safe-mode behavior
- [ ] Document recovery procedure
- [ ] Only then evaluate deeper shell replacement

## Non-goals for early milestones
- Replacing or patching vs0 system binaries
- Blind address-based hooks
- Disabling Sony's application manager
- Automatic boot integration before recovery is proven
