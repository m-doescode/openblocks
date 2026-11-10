#pragma once

#include "graphics/gl/rendercontext.h"
#include "graphics/gl/shaderprogram.h"
#include "graphics/gl/texture.h"

namespace graphics::gl {

class AtlasTextRenderer {
public:
    struct Layout {
        // Width and height of each character, in pixels
        int charWidth, charHeight;
        // Number of rows and columns of characters in the atlas
        int atlasRows, atlasColumns;
        // Width and height of the entire atlas, in pixels
        // Used to determine cell width/height for spaced out
        // atlases
        int atlasWidth, atlasHeight;
    };

private:
    RenderContext* renderContext;
    Texture* fontAtlas;
    ShaderProgram* atlasFontShader;
    Layout layout;

    GLuint shapeBuffer, characterBuffer, vertexArray;

public:
    AtlasTextRenderer(RenderContext& renderContext, Texture& fontAtlas,
                      const Layout& layout);
    ~AtlasTextRenderer();
    AtlasTextRenderer& operator=(const AtlasTextRenderer&) = delete;

    void drawString(std::string str, int x, int y, float scale = 1.f);
};

} // namespace graphics::gl