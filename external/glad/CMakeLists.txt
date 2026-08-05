# TODO: Why doesn't STATIC work? It causes a relocation error
add_library(glad SHARED)
add_library(glad::glad ALIAS glad)
target_sources(glad PRIVATE src/gl.cpp)
target_include_directories(glad PUBLIC include)

# TODO: Remove this, it'll surely conflict with something else
install(TARGETS glad LIBRARY)