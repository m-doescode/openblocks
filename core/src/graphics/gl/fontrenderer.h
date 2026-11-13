#pragma once

#include <map>
#include <string>

#include <freetype/freetype.h>
#include <glm/glm.hpp>

#include "graphics/gl/rendercontext.h"
#include "graphics/gl/shaderprogram.h"
#include "util/paged_array.h"

namespace graphics::gl {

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

    friend class FontFace;
    friend class Font;
};

struct FontSpecs {
    float height;
    bool stroke;

    bool operator<(const FontSpecs&) const;
};

// Wrapper to make font faces easier to use
class Font {
    FontRenderer* renderer;
    std::string fontPath;
    std::map<FontSpecs, class FontFace> fontFaces;

public:
    Font(FontRenderer&, std::string fontFile);
    ~Font();
    Font& operator=(const Font&) = delete;

    // Gets an existing font face or creates a new one
    // font faces are not destroyed until the font itself is
    // Note that the height of the font face is not guaranteed
    // to match nearestHeight, you should divide by the returned height
    // appropriately
    FontFace& getFontFace(float nearestHeight, bool stroke);

    void drawText(std::string text, float x, float y, float height = 16.f,
                  glm::vec3 color = { 1, 1, 1 }, bool drawStroke = false);

    float calcTextWidth(std::string text, float height = 16.f,
                        bool stroke = false);
};

// Encompasses a single font face (height + stroke)
class FontFace {
public:
    struct Character {
        unsigned int texIndex; // Index in the texture array
        glm::ivec2 size;       // Size of glyph
        glm::vec2 texScale;    // Glyph size cmp. to 1em
        glm::ivec2 bearing;    // Offset from baseline to left/top of glyph
        unsigned int advance;  // Offset to advance to next glyph
    };

private:
    FontRenderer* renderer;
    unsigned int _height;
    FT_Face face;
    util::paged_array<Character, 256, 4352> characters;
    GLuint fontTexture;
    unsigned int lastTextureIndex = 0;
    unsigned int textureWidth, textureHeight, textureLength;
    std::string fontPath;
    bool stroke;

    void loadCharacterPage(size_t page);

public:
    FontFace(FontRenderer&, std::string fontPath, float height, bool stroke);
    ~FontFace();
    FontFace& operator=(const FontFace&) = delete;

    void drawText(std::string text, float x, float y, float scale = 1.f,
                  glm::vec3 color = { 1, 1, 1 });

    float calcTextWidth(std::string text, float scale = 1.f);

    unsigned int height();
};

} // namespace graphics::gl