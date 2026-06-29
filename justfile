help:
    just -l

cfg:
    cmake -Bbuild -DCMAKE_BUILD_TYPE=debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON .

softcfg:
    [ -d "build" ] || just cfg

[group('rel')]
configure-mingw:
    cmake -Bbuild -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/toolchain/mingw64.cmake .

# Does not re-configure if there already is a build directory, CMake will decide
# whether to re-run the configuration step on its own
# Just run configure manually if you've made any changes and need to re-configure manually
build: softcfg
    cmake --build build --parallel

client: build
    ./build/client/openblocks-client

client-dbg: build
    gdb -q ./build/client/openblocks-client

editor: build
    ./build/editor/openblocks-editor

editor-dbg: build
    gdb -q ./build/editor/openblocks-editor
    
test: build
    ctest --test-dir=build
    
test-v: build
    ctest --test-dir=build --rerun-failed --output-on-failure
    
test-dbg: build
    gdb -q ./build/bin/obtest

# Formats staged files
fmts:
    clang-format -i $(git diff --name-only --cached --diff-filter=AM -- "*.h" "*.c" "*.cpp")

# Formats all files
fmt-all:
    clang-format -i $(find . -iname "*.cpp" -or -iname "*.c" -or -iname "*.h" -not -path "./build/*" -not -path "./external/*" )