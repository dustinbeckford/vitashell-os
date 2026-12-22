/*
 * VitaShell OS shell integration M0.
 *
 * Intentionally inert: this module only provides the standard user-plugin
 * lifecycle entry points. It does not hook or inspect SceShell, call taiHEN,
 * allocate resources, change input/rendering, or launch applications.
 */
#include <psp2/kernel/modulemgr.h>

int module_start(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    return SCE_KERNEL_STOP_SUCCESS;
}

void _start(void) __attribute__((weak, alias("module_start")));
