add_executable(openblocks-client)
target_link_libraries(openblocks-client PRIVATE openblocks::core glfw glad::glad)

target_sources(openblocks-client PRIVATE
    src/main.cpp
)

install(TARGETS openblocks-client RUNTIME)

# Copy libraries used by Windows
install(FILES $<TARGET_RUNTIME_DLLS:openblocks-client> DESTINATION ${CMAKE_INSTALL_BINDIR})