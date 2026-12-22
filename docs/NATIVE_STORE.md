# Native PSVitaAlive Store integration

## Goal
Provide a native Store tab inside VitaShell OS. Users should not need to install PSVitaAlive as a second application. VitaShell OS will consume public catalog data and render its own PS5-inspired catalog UI.

## Upstream catalog endpoints
- https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog.json — Homebrew
- https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog_psvita_games.json — PS Vita
- https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog_psp_games.json — PSP
- https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/catalog_ps1_games.json — PS1
- https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/categories.json — categories

Start with Homebrew only. Other catalogs are separate milestones and require additional distribution-rights review.

## Architecture
1. A worker thread downloads the selected catalog with bounded response size and connection/transfer timeouts.
2. Download to a temporary file, validate JSON structure and minimum expected fields, then atomically promote it to cache.
3. Keep the last known-good cache if network refresh fails.
4. Parse only fields needed by Store UI; avoid duplicate full JSON documents and decoded record arrays in memory.
5. Fetch artwork on demand into a bounded cache. Validate image type and dimensions before texture creation.
6. Keep network and filesystem work out of the render/input loop.

## Catalog UI
- Homebrew catalog list with search and category filters.
- Product details with title, author, description, version, artwork and source attribution where available.
- Loading, offline-cache, empty, retry and malformed-record states.
- D-pad and touchscreen navigation.

## Download and installation
Catalog metadata is not permission to redistribute a binary. Each download source must be evaluated under its own terms.
- Do not use PSVitaAlive Cloudflare R2 URLs (including downloads.vegettosandev.com) unless the maintainer grants explicit written permission for this downstream app.
- Prefer independent developer-hosted, GitHub or Internet Archive links only where file rights and host terms allow the intended use.
- Do not scrape, proxy or mirror restricted files to evade the hosting restriction.
- Add a queue only after source eligibility is established.
- Use temporary downloads, size/free-space preflight, integrity checks, cancellation and cleanup.
- Validate VPK structure before promotion.
- ZIP extraction must reject absolute paths, parent traversal and unsafe symlinks, and enforce extraction limits.
- Never overwrite installed title data without a supported update/install path and user confirmation.

## Licensing and attribution
The PSVitaAlive software repository is MIT-licensed. Catalog content is not uniformly MIT-licensed: historical material remains CC0, qualifying new original catalog contributions are offered under CC BY 4.0, and generated catalogs can include independent third-party material. Commercial catalog data and third-party binaries are outside the new catalog-curation license grant.

Include appropriate PSVitaAlive attribution and a CC BY 4.0 link for material actually reused under that license. Preserve upstream author and source attribution. Do not imply PSVitaAlive endorsement.

Reference: https://github.com/VegettoSan/PSVitaAlive/blob/main/CATALOG_LICENSE.md

## Current status
This document records the reviewed integration design and constraints. It does not claim native HTTP, catalog parsing, artwork caching, downloads or installation are implemented. The Store page now stays inside VitaShell OS and exposes native catalog-section navigation. The old PSVAS1178 launch handoff has been removed from the Store input and touch paths. Catalog networking and rendering of live entries are not connected yet; the Store explicitly reports that state rather than launching another application.

## Current Homebrew schema contract

The current upstream Homebrew records use compact V2 keys. Do not assume the older readable V1 property names are present in the published JSON. The upstream schema mapping is maintained in `scripts/catalog_schema_v2.py`; this project should consume the compact names directly and tolerate absent optional fields.

| Meaning | V2 key | Handling |
|---|---|---|
| Stable catalog ID | `id` | Required identity |
| Title ID | `tid` | Optional |
| Display name | `n` | Required for display |
| Short description | `d` | Optional |
| Long description | `ld` | Optional |
| Author IDs | `aids` | Optional array |
| Category ID | `cid` | Optional |
| Subcategory IDs | `sids` | Optional array |
| Version | `v` | Optional |
| Version date | `vd` | Optional |
| Icon URL | `ic` | Optional HTTP(S) URL |
| Screenshots | `ss` | Optional array of HTTP(S) URLs |
| Links | `l` | Optional array; inspect link type |
| Record status | `st` | Optional |

A primary Homebrew VPK link is represented by a link object with `t: "Download"`, `n: "VPK"`, `u: <URL>`, and optionally `rec: true`. Do not assume the first link is installable. Ignore all non-HTTP(S) URLs and never treat an informational link as a binary download.

A representative current V2 record is available at:
https://raw.githubusercontent.com/VegettoSan/PSVitaAlive/main/apps/2048-vita.json

The published `catalog.json` is generated from canonical records. Never scrape or depend on the source `apps/` directory as the live catalog API.

### Parser safety rules

- Bound the catalog byte size before parsing.
- Bound item count, string length, link count and screenshot count.
- Skip malformed individual records without invalidating otherwise valid catalog data.
- Reject duplicate stable IDs or deterministically retain the first valid occurrence.
- Treat every remote field as untrusted display data; sanitize control characters before drawing.
- Store source URLs exactly as supplied after validating scheme and length.
- Keep author/category metadata optional so a missing secondary endpoint does not make the catalog unusable.

## Parser implementation status

A first C parser now exists at `src/store/catalog.c` with its public data structures in `src/store/catalog.h`, and is included in the application target. It recognizes the compact V2 Homebrew fields needed for a first list/detail view and only selects a VPK URL from a link explicitly typed `Download` and named `VPK`.

This is parser groundwork, not a complete Store. It currently:
- accepts a bounded input buffer up to 4 MiB;
- uses a fixed 32,768-token arena (512 KiB) outside the thread stack;
- stores at most 64 records;
- skips malformed records, oversized display strings, escaped display strings and duplicate IDs;
- does not decode JSON escapes or fetch network data;
- does not establish download permission or install binaries.

The fixed token arena may reject a full upstream catalog if it contains more than 32,768 JSON tokens. Before wiring the live endpoint, benchmark the current feed and replace the whole-document token table with a streaming/record-at-a-time parser if needed. The 4 MiB byte cap and token cap must be checked against the live catalog before claiming compatibility.


## Unified-interface implementation update

- The Store is now a first-party VitaShell OS page with integrated Featured, Homebrew, Vita, PSP and PS1 section navigation.
- Removed the Store's external PSVAS1178 launch action from controller and touch input.
- No separate PSVitaAlive process is launched by the Store.
- The catalog parser's 32,768-token arena is static rather than a large local stack allocation. This avoids placing roughly 512 KiB on the Vita main thread stack. The parser is single-instance and non-reentrant; invocations must be serialized.
- Added the fixed-width integer header required by its token representation.

The current upstream client has advanced well beyond the original compact catalog parser: its README describes four catalog families, on-demand image caching, a download queue, VPK/ZIP installation, and account/community functionality. Reuse should be evaluated module by module rather than copying the whole app or duplicating its renderer. The upstream client's C++ modules and dependencies are not yet linked into this C application.

Reference implementation: https://github.com/VegettoSan/PSVitaAlive/tree/main/Client%20PSVitaAlive

**Not yet implemented:** HTTP transport, background catalog refresh, live catalog parsing into the Store UI, artwork loading, download queue, installation pipeline, account/community integration. No Vita hardware test has been performed for this change.


## Native cache and HTTPS refresh milestone

The Store now loads a validated Homebrew catalog from `ux0:data/vitashell-os/catalog.json` at startup and renders up to 64 parsed records in its native list/detail view. D-pad and touch input navigate the list; Cross opens details and Circle returns. Featured and Homebrew currently share the Homebrew cache; Vita/PSP/PS1 tabs are explicit unavailable states until their independent feeds and rights checks are implemented.

A background worker now fetches the public Homebrew JSON endpoint with Vita `SceHttp`, enforces the 4 MiB response limit and HTTP 200 status, validates the full catalog before writing, and promotes a temporary file while retaining a backup during replacement. TLS server, hostname, validity-period and known-CA checks are explicitly enabled. If the device trust store cannot validate the endpoint, refresh fails closed and the existing cache remains available. The UI starts a refresh on launch and supports retry with SELECT.

The parser now scans the top-level array and parses one object at a time. The live feed measured 3,019,889 bytes and approximately 129,911 string/container tokens in the previous whole-document approach, which exceeded its 32,768-token capacity. Streaming per-record parsing avoids requiring a giant whole-catalog token arena.

This milestone is source-implemented but not yet CI- or hardware-verified. The worker/network stack initialization, TLS trust behavior on 3.65 Enso, SceHttp response handling, and cache promotion need build and physical-device testing. No TLS verification bypass is included.
