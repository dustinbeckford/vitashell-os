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

target_link_libraries(vitashell_os
    vita2d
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
