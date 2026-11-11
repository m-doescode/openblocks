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

    GLuint textVBO, textVAO;

public:
    FontRenderer(RenderContext& renderContext);
    ~FontRenderer();
    FontRenderer& operator=(const FontRenderer&) = delete;

    friend Font;
};

class Font {
public:
    struct Character {
        unsigned int ID;      // ID handle of the glyph texture
        glm::ivec2 size;      // Size of glyph
        glm::ivec2 bearing;   // Offset from baseline to left/top of glyph
        unsigned int advance; // Offset to advance to next glyph
    };

private:
    FontRenderer* renderer;
    unsigned int height;
    Character characters[128];
    Character strokeCharacters[128];

public:
    Font(FontRenderer&, std::string fontFile);
    ~Font();
    Font& operator=(const Font&) = delete;

    void drawText(std::string text, float x, float y, float scale = 1.f,
                  glm::vec3 color = { 1, 1, 1 }, bool drawStroke = false);

    float calcTextWidth(std::string text, float scale = 1.f, bool stroke = false);
};

} // namespace graphics::gl