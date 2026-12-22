# Shell integration M0: no-op plugin validation

## Status

Branch: `feat/shell-integration-m0`

M0 is deliberately narrower than a custom home-screen implementation. Its
purpose is to prove that a user-mode taiHEN plugin can be built, loaded in the
SceShell (`*main`) process, and removed cleanly on the project's PCH-1000 /
3.65 Enso target without changing the user experience.

## Scope

M0 may:

- Build a minimal user-mode plugin (`.suprx`) with the VitaSDK toolchain.
- Export the standard module start/stop entry points.
- Perform no UI work and make no changes to SceShell state.
- Be installed manually and enabled only by an explicit, temporary config edit.
- Be disabled by removing its single config entry and rebooting.

M0 must not:

- Hook SceShell, ScePaf, SceLibPvf, or any other module.
- Read undocumented SceShell structures or dereference pointers obtained from
  undocumented interfaces.
- Change rendering, input routing, page visibility, app launching, or Sony
  system behavior.
- Patch kernel/system code, use firmware offsets, or write to system partitions.
- Add itself to the user's taiHEN configuration automatically.

## Configuration model

taiHEN documents `main` as the special title section for SceShell. The
eventual test entry is a single user-plugin path under `*main`, for example:

```ini
*main
ux0:tai/vitashell-shell-m0.suprx
```

This is documentation only. Do not add the entry to a device configuration
until the plugin artifact has been built, inspected, and its recovery path is
ready. Keep a backup of the active config and preserve all existing entries.

## Validation gates

1. **Build gate:** compile the plugin with the supported VitaSDK toolchain;
   produce the `.velf` and `.suprx` outputs; inspect the ELF/SELF metadata,
   import table, and entry points with VitaSDK tooling.
2. **Static gate:** inspect the generated VELF/SELF with VitaSDK tools. Confirm
   the expected module metadata and start/stop exports, and that the only
   intentional external import is `sceKernelGetModuleIdByAddr` from the
   documented kernel module manager stub. Reject tai hooks, ScePaf, SceLibPvf,
   undocumented SceShell interfaces, and any additional imports.
3. **Load gate:** on the exact PCH-1000 / 3.65 Enso device, enable the single
   entry manually only after confirming the backup/recovery procedure.
4. **Stability gate:** cold boot, confirm normal LiveArea behavior, launch and
   close several applications, open/close quick menu, suspend/resume, and
   reboot. Repeat with the entry removed.
5. **Evidence gate:** record firmware, plugin hash, boot outcome, observed
   behavior, and any logs. A successful build is not proof of successful
   on-device loading.

## Exit criteria

M0 is complete only when the plugin builds reproducibly, its module metadata
and imports are inspected, and repeated on-device load/disable cycles pass
without changing normal SceShell behavior. Lifecycle observation is a later
milestone and requires a documented, version-specific interface. No hooks are
part of M0.

## References

- taiHEN plugin loading and the special `*main` SceShell section:
  https://github.com/yifanlu/taiHEN
- Vita module format and module start/stop exports:
  https://github.com/vitasdk/vita-toolchain/blob/master/doc/specifications.pdf
- Existing project risk analysis:
  [SHELL_INTEGRATION_RESEARCH.md](SHELL_INTEGRATION_RESEARCH.md)
