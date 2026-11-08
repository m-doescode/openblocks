#pragma once

#include <optional>
#include "graphics/gl/mesh.h"
#include "graphics/gl/meshdescription.h"
#include "graphics/gl/rendercontext.h"

namespace scene::internal {

extern graphics::gl::MeshDescription partMeshDescription;

extern graphics::gl::Mesh* cubeMesh;
extern graphics::gl::Mesh* wedgeMesh;
extern graphics::gl::Mesh* sphereMesh;
extern graphics::gl::Mesh* arrowMesh;
extern graphics::gl::Mesh* outlineMesh;
extern graphics::gl::Mesh* cylinderMesh;
extern graphics::gl::Mesh* cylinderCheapMesh;

void setupMeshes(graphics::gl::RenderContext&);
void cleanupMeshes();

}