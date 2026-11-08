#pragma once

#include <glad/gl.h>

#include "graphics/gl/meshdescription.h"
#include "graphics/gl/rendercontext.h"
#include "util/nocopy.h"

namespace graphics::gl {

class DrawPass;

class Mesh : util::nocopy {
    const MeshDescription* description;
    bool dynamic;

    GLuint vertexBuffer;
    size_t vertexCount;
public:
    Mesh(RenderContext& context, const MeshDescription& description, bool dynamic = false);
    ~Mesh();

    void uploadMeshData(void* data, size_t size);

    friend DrawPass;
};

} // namespace graphics::gl