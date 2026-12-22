# Agent Handoff: Native PSVitaAlive Store

## Mission

Continue the native Store integration in VitaShell OS. The Store must remain part of one application: one renderer, navigation system, theme/settings system, download manager and notification system. Do not launch or embed the separate PSVitaAlive app.

Target hardware: PS Vita PCH-1000 OLED, firmware 3.65 Enso.

## Repository state

- Repository: `dustinbeckford/vitashell-os`
- Branch: `feat/native-psvitaalive-store`
- PR: #4, currently open and draft, based on `feat/ps5-dashboard-redesign`
- Latest known branch commit at handoff: `85e842f68ec9bc5c79dabd0b0f3916184bb94f97`
- Do not merge, retarget, or push to `main` unless explicitly requested.

## What is implemented in source

- Native Store page with Featured, Homebrew, Vita, PSP and PS1 section navigation.
- Removed the external `PSVAS1178` launch action from Store touch/controller paths.
- Compact V2 Homebrew catalog parser in `src/store/catalog.c`.
- Per-record streaming parser to avoid tokenizing the full ~3 MB feed in one arena.
- Parser retains up to 64 valid entries; token arena is static and parser is single-instance/non-reentrant.
- Persistent cache at `ux0:data/vitashell-os/catalog.json`.
- Startup cache load and native list/detail rendering.
- Background SceHttp catalog refresh from:
  `https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog.json`
- 4 MiB response cap, HTTP 200 requirement, validation before cache promotion, temporary-file/backup replacement.
- Explicit TLS verification flags are enabled; no insecure TLS fallback is intended.
- SELECT retries refresh.
- Workflow file was changed to include pushes to this feature branch.

## CI status

The compile errors fixed in `76fb87f` are resolved: CI passed for `76fb87f`, `85e842f`, `aa7c1f9`, `382a130` and `0b2a8fb`. Check the current head's run before reporting a build as green.

CI also runs `tests/test_catalog.c` (host parser tests) and `tests/check_vpk.py` (package contents, title ID and SELF header).

## Pre-hardware-test fixes

- Theme controls no longer run on the Account page. Theme Studio opens from Settings.
- The System tab shows the system overview and plugin inventory (LEFT / RIGHT switches).
- Settings rows open by touch; the hero-artwork toggle responds to CROSS.
- Featured artwork waits for the GPU before its texture is freed.
- `sceSslInit` is called before HTTPS use, and `SceSsl_stub` is linked.
- A leftover `catalog.json.previous` no longer blocks refreshes; the loader restores it if the main cache is missing.
- A failed refresh shows the failing step, SDK code and SSL detail on the Store page.
- Stock 3.65 lacks TLS 1.2. HTTPS refresh is expected to need iTLS-Enso or an equivalent. Certificate checks stay on.

## Deferred physical Vita remote-debugging task: Friends and Trophies

The user has agreed to arrange remote access to their PS Vita later. Do not block source-side research or implementation on this access, and do not assume remote access is currently available.

Target console:
- PS Vita PCH-1000 OLED
- Firmware 3.65 Enso

When the user is ready, establish a user-approved remote diagnostic workflow (prefer FTP over the user's local network, or USB/log-file transfer). Do not request or store PSN passwords, account tokens, or other credentials. Do not expose the console to the public internet or add persistent remote-access services.

Use a small diagnostic homebrew build to report actual availability and return codes for:
- PSN account/session identity APIs available to ordinary homebrew.
- Native Friends APIs: friend-list count/entries and online-status/context state.
- Native Trophy APIs: local trophy context/handle initialization, game/set metadata, trophy metadata and earned/unlocked state.
- Network and NP service initialization state.

Collect logs and exact firmware/API return codes from the console. Use those results to finish the real-data Friends and Account/Trophy pages. Distinguish locally available trophy data from PSN-dependent profile/presence data. If a service is unavailable to ordinary homebrew on 3.65 Enso, show a truthful unavailable/error state rather than simulated data.

Before remote testing, independently verify VitaSDK headers, NIDs, function signatures, structures and link stubs against authoritative VitaSDK/firmware documentation. Do not guess ABI definitions. Keep the implementation behind a small service abstraction so host-side builds/tests remain possible. No SceShell patching, system-partition writes, credential collection or fabricated friend/trophy values.

Acceptance criteria:
1. Friends and Account pages contain no placeholder marketing copy or invented values.
2. Every displayed friend, presence indicator, trophy count and unlock state comes from a verified Vita API result.
3. Loading, no-friends, no-trophy-set, signed-out, service-unavailable and API-error states are distinguishable.
4. Diagnostic logs and build results are recorded in this handoff.
5. Physical validation is reported separately from CI compilation and VPK inspection.

## Immediate next actions

1. Confirm the current PR head and check for a workflow run after `85e842f`. If no run appears, inspect GitHub Actions events/permissions and use an authorized manual dispatch if available. Do not invent a run result.
2. Fetch the latest job logs and fix any remaining compiler/linker errors on this branch.
3. Add host-side tests for `src/store/catalog.c` and run them in CI. Cover:
   - compact V2 valid records;
   - nested arrays/objects and strings containing commas, braces or brackets;
   - escaped JSON strings and malformed individual records;
   - duplicate IDs;
   - more than 64 records;
   - malformed/truncated arrays, trailing commas and trailing garbage;
   - oversized feed and unusually large individual records.
4. Review parser correctness. The scanner tracks nested braces/brackets and quoted strings. The current string copier rejects escaped strings rather than decoding them. Confirm malformed-record handling and token bounds under tests.
5. Review network worker lifecycle and synchronization. Current `volatile` status/worker globals are not a complete synchronization strategy. Avoid restarting while the old worker is exiting; handle already-initialized network modules and network connectivity deliberately.
6. Verify SceHttp and TLS trust-store behavior on VitaSDK and then on physical 3.65 Enso hardware. Keep certificate checks enabled and fail closed if trust validation fails.
7. Add search/category filtering and richer detail fields, then bounded on-demand artwork caching with image validation.
8. Only after licensing/source eligibility review, add download queue and safe VPK installation. Do not use PSVitaAlive Cloudflare R2 download URLs without explicit written permission.

## Known limitations / risks

- No build pass has been confirmed after the latest source fix.
- No physical Vita test of native Store networking or catalog refresh has occurred.
- TLS flags are enabled, but actual root CA/trust-store availability on the target firmware is unverified.
- Network initialization/termination and worker state need lifecycle review.
- Parser does not decode JSON escapes; escaped display strings are skipped.
- Parser stores a maximum of 64 entries; search/paging is not implemented.
- Artwork fetching/caching is not implemented.
- Download queue, VPK/ZIP installer, integrity checks, cancellation and update handling are not implemented.
- Vita/PSP/PS1 sections are placeholders/unavailable states; only Homebrew feed is connected.
- Do not treat catalog metadata as permission to redistribute binaries.

## Upstream and licensing constraints

Upstream catalog:
`https://github.com/VegettoSan/PSVitaAlive`

- Homebrew feed: `https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog.json`
- Compact V2 schema mapping: upstream `scripts/catalog_schema_v2.py`
- Catalog listing does not grant rights to redistribute the linked binaries.
- Historical catalog snapshot material is CC0; qualifying newer original curation is CC BY 4.0 to the extent contributors have rights.
- Third-party binaries and commercial catalog material are outside the new curation license grant.
- Do not use `downloads.vegettosandev.com` / upstream R2-hosted download URLs without explicit written permission.
- Preserve upstream and author attribution where required; do not imply endorsement.

## Design and safety constraints

- Keep the unified PS5-inspired Vita UI: dark navy/black, electric-blue accents, cinematic hero, horizontal art carousel, translucent quick settings, Vita button prompts and touchscreen support.
- Keep stock LiveArea recoverable.
- Do not patch SceShell, write to system partitions, or install shell hooks as part of this Store work.
- Do not claim hardware validation from CI success.
- Do not merge PR #4 without explicit user direction.

## Handoff reporting

When updating the user, separate:
- source changes committed;
- CI build/test status;
- VPK artifact availability;
- physical hardware validation.

Always report exact commit SHA and workflow result when available.