# TODO: Why doesn't STATIC work? It causes a relocation error
add_library(glad INTERFACE)
add_library(glad::glad ALIAS glad)
target_sources(glad PUBLIC src/gl.cpp)
target_include_directories(glad INTERFACE include)
