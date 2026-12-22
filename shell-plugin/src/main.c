#include <psp2/kernel/modulemgr.h>

/*
 * VitaShell OS Shell Observer, milestone M0.
 *
 * This is an inert module entry-point skeleton. It deliberately performs no
 * SceShell hooks, memory inspection, rendering, input interception, or
 * lifecycle changes. The target is compiled as a Vita SELF by VitaSDK; module
 * metadata is supplied by the toolchain rather than unsupported macros.
 */

int module_start(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    return SCE_KERNEL_STOP_SUCCESS;
}
