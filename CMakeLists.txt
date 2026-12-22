cmake_minimum_required(VERSION 3.16)
project(vitashell_os C)

if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "VITASDK is not set. Install VitaSDK and export VITASDK.")
endif()

include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "VitaShell OS")
set(VITA_TITLEID "VSHL00001")
set(VITA_VERSION "01.00")

add_executable(vitashell_os src/main.c src/content/library.c)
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

# Shell M0 is a separate user-mode taiHEN plugin target. It is deliberately
# inert and does not modify or hook SceShell.
add_executable(vitashell_shell_m0 src/shell_m0/main.c)
target_compile_options(vitashell_shell_m0 PRIVATE -Wall -Wextra -O2)
target_link_options(vitashell_shell_m0 PRIVATE -nostartfiles)
target_link_libraries(vitashell_shell_m0
    -Wl,--no-as-needed
    SceLibKernel_stub
    -Wl,--as-needed
)
vita_create_self(vitashell-shell-m0.suprx vitashell_shell_m0
    CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/src/shell_m0/vitashell_shell_m0.yml"
    UNSAFE
)
