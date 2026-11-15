add_library(openblocks-core)
add_library(openblocks::core ALIAS openblocks-core)

if (UNIX)
    set(PLATFORM_NAME unix)
elseif(WIN32)
    set(PLATFORM_NAME win)
endif()

target_sources(openblocks-core PRIVATE
    # External libraries
    src/stb.cpp

    # Assets
    src/asset/asset.cpp

    # Data
    src/enum/surface.cpp
    src/types/vector.cpp
    src/types/cframe.cpp
    src/types/signal.cpp
    src/types/enum.cpp
    src/types/typeid.cpp
    src/types/value.cpp
    src/types/color3.cpp
    src/types/primitives.cpp
    src/types/ref.cpp

    # Misc
    src/common.cpp
    src/math_helper.cpp
    src/logger.cpp
    src/panic.cpp
    src/timeutil.cpp
    src/handles.cpp
    src/serialization/xml.cpp
    src/frustum.cpp
    src/torus.cpp
    
    # Graphics
    src/graphics/gl/atlastextrenderer.cpp
    src/graphics/gl/cubemaptexture.cpp
    src/graphics/gl/drawpass.cpp
    src/graphics/gl/fontrenderer.cpp
    src/graphics/gl/mesh.cpp
    src/graphics/gl/rendercontext.cpp
    src/graphics/gl/shaderprogram.cpp
    src/graphics/gl/texture.cpp
    src/graphics/gl/texture3d.cpp

    # Scene
    src/scene/defaultmesh.cpp
    src/scene/g2d.cpp
    src/scene/handles.cpp
    src/scene/part.cpp
    src/scene/scene.cpp
    src/scene/selection.cpp

    # World
    src/objects/service/jointsservice.cpp
    src/objects/service/workspace.cpp
    src/objects/datamodel.cpp
    src/objects/joint/weld.cpp
    src/objects/joint/jointinstance.cpp
    src/objects/joint/rotate.cpp
    src/objects/joint/snap.cpp
    src/objects/joint/rigidjoint.cpp
    src/objects/joint/rotatev.cpp
    src/objects/joint/motor6d.cpp
    src/objects/pvinstance.cpp
    src/objects/part/part.cpp
    src/objects/part/basepart.cpp
    src/objects/part/wedgepart.cpp
    src/partselection.cpp

    # Physics
    src/physics/impl/jolt/assembly.cpp
    src/physics/impl/jolt/filter.cpp
    src/physics/impl/jolt/physics.cpp
    src/physics/impl/jolt/shapes.cpp
    src/physics/impl/jolt/world.cpp
    src/physics/assembly.cpp
    src/physics/world.cpp
    src/physics/physics.cpp
    
    # Other objects
    src/objects/camera.cpp
    src/objects/message.cpp
    src/objects/hint.cpp
    src/objects/service/cameracontroller.cpp
    src/objects/service/charactercontroller.cpp
    src/objects/service/selection.cpp
    src/objects/base/service.cpp
    src/objects/base/instance.cpp
    src/objects/folder.cpp
    src/objects/model.cpp
    src/objects/humanoid.cpp
    
    # Scripting
    src/objects/service/script/serverscriptservice.cpp
    src/objects/service/script/scriptcontext.cpp
    src/objects/part/clickdetector.cpp
    src/objects/script.cpp
    src/lua/instancelib.cpp
    src/lua/enum.cpp
    
    # Platform
    src/platform/${PLATFORM_NAME}/platform.cpp

    # Generated
    # until reflection module is rewritten, we keep around generated files
    generated/enum/part.cpp
    generated/enum/surface.cpp
    generated/datatypes/vector.cpp
    generated/datatypes/cframe.cpp
    generated/datatypes/enum.cpp
    generated/datatypes/color3.cpp

    ${CMAKE_CURRENT_BINARY_DIR}/src/version.cpp

    # Reflection (temporary)
    # TODO: This is position dependent. That's not a good sign
    src/meta.cpp
    src/enum/meta.cpp
)

# Add version info into the build
include(version)

target_include_directories(openblocks-core PUBLIC src)
target_link_libraries(openblocks-core glad::glad glm::glm stb::stb tl::expected Jolt::Jolt pugixml::pugixml Freetype::Freetype glm::glm libluajit)
target_compile_definitions(openblocks-core PRIVATE ${OPENBLOCKS_PLATFORM_DEFINITIONS})

include(GNUInstallDirs)
install(TARGETS openblocks-core LIBRARY)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_INSTALL_DATADIR}/openblocks)

# Copy libraries used by Windows
if (BUILD_SHARED_LIBS)
    install(FILES $<TARGET_RUNTIME_DLLS:openblocks-core> DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()