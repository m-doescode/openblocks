enable_testing()
include(CTest)
include(Catch)

add_executable(openblocks-test)

target_sources(openblocks-test PRIVATE
    src/common.cpp
    src/lua/luaenum.cpp
    src/lua/luageneric.cpp
    src/lua/luainst.cpp
    src/lua/luamethod.cpp
    src/lua/luasched.cpp
    src/lua/luasignal.cpp
    src/objectmodel/basic.cpp
    src/objectmodel/datamodel.cpp
    src/objectmodel/hierarchyutils.cpp
    src/objectmodelv2/typemeta.cpp
    src/objectmodelv2/members.cpp
    src/objectmodelv2/categories.cpp
    src/objectmodelv2/inheritance.cpp
    src/physics/assembly.cpp
    src/physics/move.cpp
    src/reflect/value.cpp
    src/reflect/type.cpp
    src/serialization/xml.cpp
)

target_link_libraries(openblocks-test PRIVATE openblocks::core Catch2::Catch2WithMain)
target_include_directories(openblocks-test PRIVATE src)
target_compile_definitions(openblocks-test PRIVATE ${OPENBLOCKS_PLATFORM_DEFINITIONS})
catch_discover_tests(openblocks-test)