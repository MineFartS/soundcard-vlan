cmake_minimum_required(VERSION 3.14)
project(soundcard_vlan C CXX)

include(ExternalProject)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 11)

# ==============================================================================
# tncattach
# ==============================================================================

ExternalProject_Add(tncattach_ext
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tncattach"
    CONFIGURE_COMMAND ""
    BUILD_IN_SOURCE 1
    BUILD_COMMAND make
          COMMAND sh -c "ar rcs libtncattach.a *.o"
    INSTALL_COMMAND ""
    BUILD_BYPRODUCTS "${CMAKE_CURRENT_SOURCE_DIR}/tncattach/libtncattach.a"
)

add_library(tncattach_lib STATIC IMPORTED GLOBAL)
set_target_properties(tncattach_lib PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/tncattach/libtncattach.a"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/tncattach"
)
add_dependencies(tncattach_lib tncattach_ext)

# ==============================================================================
# tty0tty
# ==============================================================================

ExternalProject_Add(tty0tty_ext
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tty0tty"
    CONFIGURE_COMMAND ""
    BUILD_IN_SOURCE 1
    BUILD_COMMAND make
    INSTALL_COMMAND ""
    BUILD_BYPRODUCTS "${CMAKE_CURRENT_SOURCE_DIR}/tty0tty/tty0tty.ko"
)

# ==============================================================================
# direwolf
# ==============================================================================

add_subdirectory(direwolf)

add_dependencies(direwolf tncattach_ext tty0tty_ext)

target_link_libraries(direwolf PRIVATE tncattach_lib)
target_include_directories(direwolf PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tncattach")
target_compile_definitions(direwolf PRIVATE ENABLE_UNIFIED_VLAN=1)

