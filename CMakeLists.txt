cmake_minimum_required(VERSION 3.16)
project(vitashell_os C)

if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "VITASDK is not set. Install VitaSDK and export VITASDK.")
endif()

include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "VitaShell OS")
set(VITA_TITLEID "VSHL00001")
set(VITA_VERSION "01.00")

add_executable(vitashell_os src/main.c src/content/library.c src/content/media.c src/store/catalog.c src/store/cache.c src/store/network.c)
target_compile_options(vitashell_os PRIVATE -Wall -Wextra -O2)

# vita2d is a static library: its transitive dependencies must be linked
# explicitly by VitaSDK applications, after vita2d (GNU ld link order).
target_link_libraries(vitashell_os
    vita2d
    png
    z
    m
    c
    SceGxm_stub
    ScePgf_stub
    ScePvf_stub
    SceCommonDialog_stub
    SceSysmodule_stub
    SceNet_stub
    SceNetCtl_stub
    SceKernelThreadMgr_stub
    SceHttp_stub
    SceSsl_stub
    SceDisplay_stub
    SceCtrl_stub
    SceTouch_stub
    ScePower_stub
    SceRtc_stub
    SceLibKernel_stub
    SceIofilemgr_stub
    SceAppMgr_stub
)

vita_create_self(eboot.bin vitashell_os UNSAFE)
vita_create_vpk(vitashell-os.vpk ${VITA_TITLEID} eboot.bin
    VERSION ${VITA_VERSION}
    NAME "${VITA_APP_NAME}"
)
