add_executable(openblocks-client)
target_link_libraries(openblocks-client PRIVATE openblocks::core glfw glad::glad)

target_sources(openblocks-client PRIVATE
    src/main.cpp
)

install(TARGETS openblocks-client RUNTIME)