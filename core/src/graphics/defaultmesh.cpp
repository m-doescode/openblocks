#include "defaultmesh.h"
#include "graphics/gl/meshdescription.h"
#include "meshdata.h"

using namespace graphics::gl;

MeshDescription partMeshDescription = {
    8 * sizeof(float),
    {
        { 0, 3 * sizeof(float), VertexAttribute::VEC3F },
        { 3 * sizeof(float), 3 * sizeof(float), VertexAttribute::VEC3F },
        { 6 * sizeof(float), 2 * sizeof(float), VertexAttribute::VEC2F },
    },
};

Mesh* cubeMesh;
Mesh* wedgeMesh;
Mesh* sphereMesh;
Mesh* arrowMesh;
Mesh* outlineMesh;
Mesh* cylinderMesh;
Mesh* cylinderCheapMesh;

void scene::internal::setup(RenderContext& renderContext) {
    cubeMesh = new Mesh(renderContext, partMeshDescription);
    cubeMesh->uploadMeshData(CUBE_VERTICES, sizeof(CUBE_VERTICES));
    wedgeMesh = new Mesh(renderContext, partMeshDescription);
    wedgeMesh->uploadMeshData(WEDGE_VERTICES, sizeof(WEDGE_VERTICES));
    sphereMesh = new Mesh(renderContext, partMeshDescription);
    sphereMesh->uploadMeshData(SPHERE_VERTICES, sizeof(SPHERE_VERTICES));
    arrowMesh = new Mesh(renderContext, partMeshDescription);
    arrowMesh->uploadMeshData(ARROW_VERTICES, sizeof(ARROW_VERTICES));
    outlineMesh = new Mesh(renderContext, partMeshDescription);
    outlineMesh->uploadMeshData(OUTLINE_VERTICES, sizeof(OUTLINE_VERTICES));
    cylinderMesh = new Mesh(renderContext, partMeshDescription);
    cylinderMesh->uploadMeshData(CYLINDER_VERTICES, sizeof(CYLINDER_VERTICES));
    cylinderCheapMesh = new Mesh(renderContext, partMeshDescription);
    cylinderCheapMesh->uploadMeshData(CYLINDER_CHEAP_VERTICES, sizeof(CYLINDER_CHEAP_VERTICES));
}

void scene::internal::cleanup() {
    delete cubeMesh;
    delete wedgeMesh;
    delete sphereMesh;
    delete arrowMesh;
    delete outlineMesh;
    delete cylinderMesh;
    delete cylinderCheapMesh;
}