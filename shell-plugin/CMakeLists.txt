cmake_minimum_required(VERSION 3.16)
project(vitashell_shell_observer C)

if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "VITASDK is not set. Install VitaSDK and export VITASDK.")
endif()

include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

add_executable(vitashell_shell_observer src/main.c)
target_compile_options(vitashell_shell_observer PRIVATE -Wall -Wextra -Werror -O2)
target_link_libraries(vitashell_shell_observer
    SceLibKernel_stub
)

# A separate user plugin artifact. It is intentionally not installed or
# registered in taiHEN config by this project.
vita_create_self(vitashell-shell-observer.skprx vitashell_shell_observer UNSAFE)
