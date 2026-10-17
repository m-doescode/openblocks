#pragma once

#include <glad/gl.h>

#include "graphics/gl/meshdescription.h"
#include "graphics/gl/rendercontext.h"
#include "util/nocopy.h"

namespace graphics::gl {

class DrawPass;

class Mesh : util::nocopy {
    const MeshDescription* description;

    GLuint vertexBuffer;
    size_t vertexCount;
public:
    Mesh(RenderContext& context, const MeshDescription& description);
    ~Mesh();

    void uploadMeshData(void* data, size_t size);

    friend DrawPass;
};

} // namespace graphics::gl