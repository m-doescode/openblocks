include(CPM)

# tl::expected conflicts with catch2
set(EXPECTED_BUILD_TESTS OFF)

CPMAddPackage("gh:libsdl-org/SDL#release-3.4.10")
CPMAddPackage("gh:g-truc/glm#1.0.3")
CPMAddPackage("gh:nothings/stb#31c1ad37456438565541f4919958214b6e762fb4")
CPMAddPackage("gh:TartanLlama/expected@1.3.1")
CPMAddPackage("gh:catchorg/Catch2@3.15.1")
CPMAddPackage("gh:glfw/glfw#4.3")
CPMAddPackage("gh:zeux/pugixml@1.15")
CPMAddPackage("gh:nothings/stb#8cfb1605c02aee9fb6eb5d8ea559017745bd9a16") # 2.14
CPMAddPackage("gh:WohlSoft/LuaJIT#a5da8f4a31972b74254f00969111b8b7a07cf584") # v2.1
CPMAddPackage("gh:mackron/miniaudio#0.11.22")

# Patched deps

CPMAddPackage(
    NAME Jolt
    GIT_REPOSITORY "https://github.com/jrouwe/JoltPhysics"
    VERSION 5.3.0
    SOURCE_SUBDIR "Build"
    PATCHES ${CMAKE_SOURCE_DIR}/patches/jolt_farproc.patch
    # https://github.com/jrouwe/JoltPhysics/issues/1724#issuecomment-3179656866
    OPTIONS "USE_STATIC_MSVC_RUNTIME_LIBRARY OFF"
)

# TODO: Figure out why this repo causes ft2 to keep rebuilding every time
# For now, I'll just make it use CPM as a fallback
# CPMAddPackage(
CPMFindPackage(
    NAME freetype
    GIT_REPOSITORY https://github.com/aseprite/freetype2.git
    GIT_TAG VER-2-10-0
    VERSION 2.10.0
    PATCHES ${CMAKE_SOURCE_DIR}/patches/freetype_cmakever.patch
)
if (freetype_ADDED)
    add_library(Freetype::Freetype ALIAS freetype)
endif()

list(APPEND CMAKE_MODULE_PATH ${Catch2_SOURCE_DIR}/extras)

# STB
add_library(stb INTERFACE)
add_library(stb::stb ALIAS stb)
target_include_directories(stb INTERFACE ${stb_SOURCE_DIR})

# Glad
add_subdirectory(external/glad)

# Editor/Qt

if(OPENBLOCKS_BUILD_EDITOR)
    set(QT_VERSION_MAJOR 6)
    # CPMAddPackage("gh:m-doescode/qcursorconstraints#763184248eb7f1edec77b6c9a5845efc7d1e1512")
    
    find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets REQUIRED)
    add_subdirectory(external/qscintilla)
endif()