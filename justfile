VALGRIND_FLAGS := "--leak-check=full --show-leak-kinds=all --track-origins=yes --verbose --log-file=val-out.txt"

help:
    just -l

cfg:
    cmake -Bbuild -DCMAKE_BUILD_TYPE=debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DOPENBLOCKS_BUILD_TESTS=ON .

# Configure the version file
cfg-ver version: cfg
    cmake -Bbuild -DOPENBLOCKS_BUILDVER_SHORT={{version}} -DOPENBLOCKS_BUILDVER_HASH=$(git rev-parse --verify HEAD)
    cmake -Bbuild-mingw -DOPENBLOCKS_BUILDVER_SHORT={{version}} -DOPENBLOCKS_BUILDVER_HASH=$(git rev-parse --verify HEAD)

softcfg:
    [ -d "build" ] || just cfg

# Does not re-configure if there already is a build directory, CMake will decide
# whether to re-run the configuration step on its own
# Just run configure manually if you've made any changes and need to re-configure manually
build: softcfg
    cmake --build build --parallel

client: build
    ./build/client/openblocks-client

client-dbg: build
    gdb -q ./build/client/openblocks-client

client-val: build
    valgrind {{VALGRIND_FLAGS}} ./build/client/openblocks-client

editor: build
    ./build/editor/openblocks-editor

editor-dbg: build
    gdb -q ./build/editor/openblocks-editor

editor-val: build
    valgrind {{VALGRIND_FLAGS}} ./build/editor/openblocks-editor
    
test: build
    ctest --test-dir=build --output-on-failure
    
test-v: build
    ctest --test-dir=build --rerun-failed --output-on-failure
    
test-dbg: build
    gdb -q ./build/tests/openblocks-test

# See cmake/mingw-w64-x86_64.cmake
# This is necessary so Wine and Qt can find the standard library DLLs when compiling tests
export WINEPATH := `winepath -w /usr/x86_64-w64-mingw32/bin`
export WINEPREFIX := `pwd` / "build-mingw/winepfx"
export WINEQT_QPA_PLATFORM_PLUGIN_PATH := `winepath -w /usr/x86_64-w64-mingw32/lib/qt6/plugins/platforms`
#      ^~~~ Necessary because QT_ env vars are ignored by WINE
# QT_PLUGIN_PATH is not used when searching for platform plugins, so this is used instead

# Windows
cfg-win:
    cmake -Bbuild-mingw -DCMAKE_TOOLCHAIN_FILE=${PWD}/cmake/toolchain/mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DOPENBLOCKS_BUILD_TESTS=ON .

softcfg-win:
    [ -d "build-mingw" ] || just cfg-win

build-win: softcfg-win
    cmake --build build-mingw --parallel

client-win: build-win
    wine ./build-mingw/bin/openblocks-client.exe

client-dbg-win: build-win
    winedbg --gdb ./build-mingw/bin/openblocks-client.exe

editor-win: build-win
    wine ./build-mingw/bin/openblocks-editor.exe

editor-dbg-win: build-win
    winedbg --gdb ./build-mingw/bin/openblocks-editor.exe

test-win: build-win
    ctest --test-dir build-mingw

test-dbg-win: build-win
    winedbg --gdb ./build-mingw/bin/openblocks-test.exe

win-gather-dlls:
    # Source - https://stackoverflow.com/a/36388450
    # Posted by maxschlepzig, modified by community. See post 'Timeline' for change history
    # Retrieved 2026-08-05, License - CC BY-SA 3.0

    WINEDEBUG=+loaddll wine ./build-mingw/bin/openblocks-editor.exe 2>&1 >/dev/null \
        | grep Loaded \
        | grep -v 'system32\|:load_builtin_dll' \
        | awk -F'"' '{print $2}' \
        | sed -e 's@\\\\@/@g' -e 's/^[A-Z]://' \
        | sort > ./build-mingw/dll.list

cpack-win: build-win
    mkdir -p cpack-out
    (cd cpack-out; cpack -G ZIP --config ../build-mingw/CPackConfig.cmake)

# Formats staged files
fmts:
    clang-format -i $(git diff --name-only --cached --diff-filter=AM -- "*.h" "*.c" "*.cpp")

# Formats all files
fmt-all:
    clang-format -i $(find client core editor -iname "*.cpp" -or -iname "*.c" -or -iname "*.h" )

install-test-win: cfg-win
    cmake --install build-mingw --prefix install

install-test: cfg
    cmake --install build --prefix install