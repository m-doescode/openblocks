cmake_minimum_required(VERSION 4.3)
project(openblocks VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

option(BUILD_SHARED_LIBS "Build shared libraries instead of statically linking them" ON)
option(OPENBLOCKS_BUILD_TESTS "Build tests for openblocks" OFF)
option(OPENBLOCKS_BUILD_EDITOR "Build the editor (requires Qt)" ON)

# Include dependencies
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR}/cmake)
include(dependencies)

# Set platform macros
# include(detect_platform)

# Modules
add_subdirectory(core)
add_subdirectory(client)
if(OPENBLOCKS_BUILD_EDITOR)
    add_subdirectory(editor)
endif()

# Testing
if(OPENBLOCKS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# CPack
set(CPACK_PACKAGE_VERSION ${OPENBLOCKS_BUILDVER_SHORT})
include(CPack)