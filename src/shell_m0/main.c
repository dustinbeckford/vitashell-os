/*
 * VitaShell OS shell integration M0.
 *
 * Intentionally inert: this module only provides standard user-plugin
 * lifecycle entry points. It does not hook or inspect SceShell, call taiHEN,
 * allocate resources, change input/rendering, or launch applications.
 */
#include <psp2/kernel/modulemgr.h>

int module_start(SceSize args, void *argp) {
    (void)args;
    (void)argp;

    /* Keep the Vita kernel stub import table present in this minimal module. */
    volatile SceUID module_id = sceKernelGetModuleIdByAddr((void *)&module_start);
    (void)module_id;

    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    return SCE_KERNEL_STOP_SUCCESS;
}

/* Match the Vita module entry ABI exactly; no hosted C main() is required. */
int _start(SceSize args, void *argp)
    __attribute__((weak, alias("module_start")));
