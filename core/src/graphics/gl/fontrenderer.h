#pragma once

#include <string>

#include <freetype/freetype.h>
#include <glm/glm.hpp>

#include "graphics/gl/rendercontext.h"
#include "graphics/gl/shaderprogram.h"

namespace graphics::gl {

class Font;

// TTF font renderer
class FontRenderer {
    RenderContext* renderContext;
    ShaderProgram* fontShader;
    FT_Library freetype;

    GLuint shapeBuffer, characterBuffer, vertexArray;

public:
    FontRenderer(RenderContext& renderContext);
    ~FontRenderer();
    FontRenderer& operator=(const FontRenderer&) = delete;

    friend Font;
};

class Font {
public:
    struct Character {
        glm::ivec2 size;      // Size of glyph
        glm::vec2 texScale;   // Glyph size cmp. to 1em
        glm::ivec2 bearing;   // Offset from baseline to left/top of glyph
        unsigned int advance; // Offset to advance to next glyph
    };

private:
    FontRenderer* renderer;
    unsigned int _height;
    Character characters[128];
    Character strokeCharacters[128];
    GLuint fontTexture, fontTextureStroked;

public:
    Font(FontRenderer&, std::string fontFile);
    ~Font();
    Font& operator=(const Font&) = delete;

    void drawText(std::string text, float x, float y, float scale = 1.f,
                  glm::vec3 color = { 1, 1, 1 }, bool drawStroke = false);

    float calcTextWidth(std::string text, float scale = 1.f, bool stroke = false);

    unsigned int height();
};

} // namespace graphics::gl