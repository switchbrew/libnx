cmake_minimum_required(VERSION 3.13)

set(DKP_PLATFORM_BOOTSTRAP TRUE)

project(nx LANGUAGES C ASM)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${NX_ROOT}" CACHE PATH "" FORCE)
endif()

#------------------------------------------------------------------------------

# Define static library target
add_library(${PROJECT_NAME} STATIC)
set_target_properties(${PROJECT_NAME} PROPERTIES DEBUG_POSTFIX "d")

if (NINTENDO_SWITCH STREQUAL 2)
    set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "oz")
endif()

# Add compiler flags
target_compile_options(${PROJECT_NAME} PRIVATE
    # Common C/C++ options
    -Wall -Werror

    # C++ specific options
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti>

    # Special case for -iquote
    -iquote "${PROJECT_SOURCE_DIR}/include/switch"
)

# Add defines
target_compile_definitions(${PROJECT_NAME} PRIVATE
    LIBNX_NO_DEPRECATION
)

# Add include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    include
    external/bsd/include
)

# Add embedded data files
dkp_add_embedded_binary_library(${PROJECT_NAME}_data
    data/default_font.bin
)
target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_data)

add_subdirectory(source)

include(GNUInstallDirs)

# Install the library
install(
    TARGETS ${PROJECT_NAME}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# Install default icon
install(
    FILES
        default_icon.jpg
        switch.ld
        switch.specs
        switch_rules
    DESTINATION ${CMAKE_INSTALL_PREFIX}
)

# Install headers
install(
    DIRECTORY ${PROJECT_SOURCE_DIR}/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING
        PATTERN "*.h"
        PATTERN "*.hpp"
)

# Install BSD headers
install(
    DIRECTORY ${PROJECT_SOURCE_DIR}/external/bsd/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING
        PATTERN "*.h"
        PATTERN "*.hpp"
)
