#include <psp2/kernel/modulemgr.h>

/*
 * VitaShell OS Shell Observer, milestone M0.
 *
 * This module deliberately performs no SceShell hooks, memory inspection,
 * rendering, input interception, or lifecycle changes. It exists to validate
 * the independent taiHEN user-plugin build/load path before any integration
 * behavior is introduced.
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

SCE_MODULE_INFO("VSHL Shell Observer", 0, 1, 0);
SCE_MODULE_START(module_start);
SCE_MODULE_STOP(module_stop);
