# Technical roadmap

## Stage 0: safe application prototype
- [x] VitaSDK project skeleton
- [x] 960×544 dashboard layout
- [x] D-pad navigation
- [x] Clock and battery indicator
- [x] Quick panel visual prototype
- [ ] Build on a VitaSDK-equipped host
- [ ] Test on PCH-1000 / 3.65 Enso

## Stage 1: real content
- [x] Enumerate up to six installed user applications by read-only ux0:app scan and param.sfo title metadata
- [ ] Add pagination and refresh for libraries larger than six titles
- [ ] Read title metadata and LiveArea artwork without modifying installed titles
- [ ] Add a bounded artwork cache
- [ ] Implement launch through validated application-manager interfaces
- [ ] Handle launch failure and return-to-dashboard behavior

## Stage 2: system integration research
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
