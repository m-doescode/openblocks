#include "mesh.h"

using namespace graphics::gl;

Mesh::Mesh(RenderContext& context, const MeshDescription& description,
           bool dynamic)
    : description(&description), dynamic(dynamic) {
    glGenBuffers(1, &vertexBuffer);
}

Mesh::~Mesh() { glDeleteBuffers(1, &vertexBuffer); }

void Mesh::uploadMeshData(void* data, size_t size) {
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, size, data,
                 dynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);
    vertexCount = size / description->vertexSize;
}