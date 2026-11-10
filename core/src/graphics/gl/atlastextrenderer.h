#pragma once

#include "graphics/gl/rendercontext.h"
#include "graphics/gl/shaderprogram.h"
#include "graphics/gl/texture.h"

namespace graphics::gl {

class AtlasTextRenderer {
    RenderContext* renderContext;
    Texture* fontAtlas;
    ShaderProgram* atlasFontShader;

    GLuint shapeBuffer, characterBuffer, vertexArray;

public:
    AtlasTextRenderer(RenderContext& renderContext, Texture& fontAtlas);
    ~AtlasTextRenderer();
    AtlasTextRenderer& operator=(const AtlasTextRenderer&) = delete;

    void drawString(std::string str, int x, int y, float scale = 1.f);
};

} // namespace graphics::gl