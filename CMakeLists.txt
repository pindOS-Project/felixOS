cmake_minimum_required(VERSION 3.16.0)

project(ferrix_root C ASM)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/musllibc")
set(KERNEL_PATH "${CMAKE_CURRENT_SOURCE_DIR}/seL4" CACHE PATH "Path to the seL4 kernel checkout")

include("${CMAKE_CURRENT_SOURCE_DIR}/seL4_tools/cmake-tool/base.cmake")

# Build the runtime and userland components under the kernel's toolchain and
# bootstrap rules so they can be packaged as the rootserver image.
add_subdirectory(musllibc ${CMAKE_BINARY_DIR}/musllibc)
add_subdirectory(sel4runtime ${CMAKE_BINARY_DIR}/sel4runtime)
add_subdirectory(burmalda ${CMAKE_BINARY_DIR}/burmalda)
add_subdirectory(ferrix-init ${CMAKE_BINARY_DIR}/ferrix-init)

# The root task is the first userland image the kernel boots.
DeclareRootserver(ferrix_init)
GenerateSimulateScript()
