#include <freetype/freetype.h>
#include <freetype/ftbitmap.h>
#include <freetype/ftstroke.h>
#include <glm/ext/matrix_clip_space.hpp>

#include "asset/asset.h"
#include "fontrenderer.h"
#include "graphics/gl/shaderprogram.h"
#include "logger.h"
#include "panic.h"
#include "util/views.h"

// clang-format off
#define VERTS_OF_RECT \
        0, 0, \
        1, 0, \
        1, 1, \
              \
        0, 0, \
        0, 1, \
        1, 1,
// clang-format on

using namespace graphics::gl;

FontRenderer::FontRenderer(RenderContext& renderContext)
    : renderContext(&renderContext) {
    // TODO: Maybe store this in a common location?
    if (FT_Error err = FT_Init_FreeType(&freetype)) {
        Logger::fatalError("Failed to initialize Freetype: [{}]", err);
        panic();
    }

    fontShader =
        new ShaderProgram("assets/shaders/font.vs", "assets/shaders/font.fs");

    // Set up buffer;
    glGenBuffers(1, &shapeBuffer);
    glGenBuffers(1, &characterBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, shapeBuffer);

    float shapeVerts[] = { VERTS_OF_RECT };

    glBufferData(GL_ARRAY_BUFFER, sizeof(shapeVerts), shapeVerts,
                 GL_STATIC_DRAW);

    glGenVertexArrays(1, &vertexArray);
    glBindVertexArray(vertexArray);

    // aPos - Shape vertex position and tex coords
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, characterBuffer);

    // aChar - Index into 2D texture array
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 7 * sizeof(float),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);

    // aOff - Per-character offset
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float),
                          reinterpret_cast<void*>(1 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    // aSize - Per-character size
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float),
                          reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribDivisor(3, 1);

    // aTexScale - Texture scale to trim out empty space
    glVertexAttribPointer(4, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float),
                          reinterpret_cast<void*>(5 * sizeof(float)));
    glEnableVertexAttribArray(4);
    glVertexAttribDivisor(4, 1);
}

FontRenderer::~FontRenderer() {
    delete fontShader;

    if (FT_Error err = FT_Done_FreeType(freetype)) {
        Logger::fatalError("Failed to free Freetype: [{}]", err);
        panic();
    }

    glDeleteBuffers(1, &shapeBuffer);
    glDeleteBuffers(1, &characterBuffer);
    glDeleteVertexArrays(1, &vertexArray);
}

////////////////////////////////////////////////////////////////////////

bool FontSpecs::operator<(const FontSpecs& other) const {
    return stroke < other.stroke ||
           (stroke == other.stroke && height < other.height);
}

////////////////////////////////////////////////////////////////////////

Font::Font(FontRenderer& fontRenderer, std::string fontFile)
    : renderer(&fontRenderer), fontPath(asset::resolvePath(fontFile)) {}

Font::~Font() {}

FontFace& Font::getFontFace(float nearestHeight, bool stroke) {
    int height = (int)nearestHeight / 8 * 8;
    // Cap the height to prevent loading the font too big
    // Also prevent sizes < 8 from being flattened to 0
    height = std::clamp(height, 8, 100);

    FontSpecs specs = { (float)height, stroke };
    auto result =
        fontFaces.try_emplace(specs, *renderer, fontPath, height, stroke);
    return result.first->second;
}

void Font::drawText(std::string text, float x, float y, float height,
                    glm::vec3 color, bool drawStroke) {
    FontFace& face = getFontFace(height, drawStroke);
    face.drawText(text, x, y, height / face.height(), color);
}

float Font::calcTextWidth(std::string text, float height, bool stroke) {
    FontFace& face = getFontFace(height, stroke);
    return face.calcTextWidth(text, height / face.height());
}

////////////////////////////////////////////////////////////////////////

static GLuint reallocTexture(GLuint textureId, int width, int height,
                             int oldDepth, int newDepth) {
    GLuint newTexture;
    glGenTextures(1, &newTexture);

    glBindTexture(GL_TEXTURE_2D_ARRAY, newTexture);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Clear the texture to avoid artifacting when scaling up
    GLuint* buf = new GLuint[width * height * newDepth]{ 0 };
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RED, width, height, newDepth, 0,
                 GL_RED, GL_UNSIGNED_BYTE, buf);
    delete[] buf;

    if (textureId != 0) {
        // TODO: Copy old data using an FBO
        // // Copy old data
        // glBindBuffer(GL_READ_BUFFER, textureId);
        // for (int i = 0; i < oldDepth; i++) {
        //     glCopyTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, i, 0, 0, width,
        //                         height);
        // }

        // Delete old texture
        glDeleteTextures(1, &textureId);
    }
    return newTexture;
}

static FontFace::Character
loadCharTexture(FT_Face& face, unsigned long j, unsigned long index,
                GLuint fontTexture, FT_BitmapGlyph& glyph_bitmap, int pad) {

    FontFace::Character character;
    glBindTexture(GL_TEXTURE_2D_ARRAY, fontTexture);
    glad_glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, index,
                         glyph_bitmap->bitmap.width, glyph_bitmap->bitmap.rows,
                         1, GL_RED, GL_UNSIGNED_BYTE,
                         glyph_bitmap->bitmap.buffer);
    if (glad_glGetError() != 0)
        Logger::debug("Error loading glyph for {} ({})", j, (char)j);

    character.texIndex = index;
    character.size =
        glm::ivec2(glyph_bitmap->bitmap.width, glyph_bitmap->bitmap.rows);

    // Prevents division by zero
    if (glyph_bitmap->bitmap.width != 0 && glyph_bitmap->bitmap.rows != 0) {
        character.texScale = {
            (float)glyph_bitmap->bitmap.width /
                (face->size->metrics.x_ppem + pad),
            (float)glyph_bitmap->bitmap.rows /
                (face->size->metrics.y_ppem + pad),
        };
    }
    character.bearing = glm::ivec2(glyph_bitmap->left, glyph_bitmap->top);
    character.advance = (unsigned int)face->glyph->advance.x;
    return character;
}

void FontFace::loadCharacterPage(size_t page) {
    // Ignore if already loaded
    if (characters.has_page(page)) return;

    FT_Stroker stroker;
    if (stroke) {
        FT_Stroker_New(renderer->freetype, &stroker);
        FT_Stroker_Set(stroker, 2 * 64, FT_STROKER_LINECAP_ROUND,
                       FT_STROKER_LINEJOIN_ROUND, 0);
    }

    // Expand texture to fit new page
    fontTexture = reallocTexture(fontTexture, textureWidth, textureHeight,
                                 textureLength, textureLength + 256);
    textureLength += 256;

    // Load each glyph
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (unsigned long i = 0; i < 256; i++) {
        unsigned long j = i + page * 256;
        int index = lastTextureIndex++;

        // load character glyph
        if (FT_Error err = FT_Load_Char(face, j, FT_LOAD_DEFAULT)) {
            Logger::error("Failed to load glyph {} in font '{}': [{}]", j,
                          fontPath, err);
            continue;
        }

        FT_Glyph glyph;
        FT_BitmapGlyph glyph_bitmap;

        FT_Get_Glyph(face->glyph, &glyph);
        if (stroke) {
            // Render stroked
            // https://stackoverflow.com/a/28078293/16255372
            FT_Glyph_StrokeBorder(&glyph, stroker, false, true);
        }
        FT_Glyph_To_Bitmap(&glyph, FT_RENDER_MODE_NORMAL, nullptr, true);
        glyph_bitmap = reinterpret_cast<FT_BitmapGlyph>(glyph);

        Character ch = loadCharTexture(face, j, index, fontTexture,
                                       glyph_bitmap, stroke ? 10 : 0);
        characters[j] = ch;
        FT_Done_Glyph(glyph);

        // Not necessary to call Bitmap_Done because the bitmap is owned by the
        // glyph
    }

    if (stroke) FT_Stroker_Done(stroker);
}

FontFace::FontFace(FontRenderer& renderer, std::string fontPath, float height,
                   bool stroke)
    : renderer(&renderer), fontPath(fontPath), stroke(stroke) {

    Logger::debug("Created font for size: {}", height);

    if (FT_Error err =
            FT_New_Face(renderer.freetype, fontPath.c_str(), 0, &face)) {
        Logger::fatalError("Failed to create font '{}': [{}]", fontPath, err);
        panic();
    }

    FT_Set_Pixel_Sizes(face, 0, height);
    this->_height = face->size->metrics.y_ppem;

    if (stroke) {
        // TODO: Figure out how to actually get the "plus-stroke" size
        textureWidth = face->size->metrics.x_ppem + 10;
        textureHeight = face->size->metrics.y_ppem + 10;
    } else {
        textureWidth = face->size->metrics.x_ppem;
        textureHeight = face->size->metrics.y_ppem;
    }

    textureLength = 0;

    // Pre-load first 256 characters, because they're pretty often used
    loadCharacterPage(0);
}

FontFace::~FontFace() {
    glDeleteTextures(1, &fontTexture);

    FT_Done_Face(face);
}

void FontFace::drawText(std::string text, float x, float y, float scale,
                        glm::vec3 color) {
    // activate corresponding render state
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA,
                GL_ONE_MINUS_SRC_ALPHA); // TODO: Figure out why when changed to
                                         // GL_ONE this causes graphical errors

    auto viewportWidth = renderer->renderContext->viewport().x,
         viewportHeight = renderer->renderContext->viewport().y;

    // Build character array
    float* characterVerts = new float[7 * text.length()];

    for (auto [i, c] : util::enumerated(text)) {
        // Make sure glyph is loaded
        loadCharacterPage(c / 256);
        Character& ch = characters[(unsigned char)c];

        // (ch.size.y - ch.bearing.y) gets us the "margin", which allows
        // us to nicely align our stroked text

        float xpos = x + ch.bearing.x * scale;
        float ypos = viewportHeight - y -
                     (this->_height + (ch.size.y - ch.bearing.y)) * scale;

        float w = ch.size.x * scale;
        float h = ch.size.y * scale;

        // aChar
        characterVerts[i * 7 + 0] = (float)ch.texIndex;

        // aOff
        characterVerts[i * 7 + 1] = xpos;
        characterVerts[i * 7 + 2] = ypos;

        // aSize
        characterVerts[i * 7 + 3] = w;
        characterVerts[i * 7 + 4] = h;

        // aTexScale
        characterVerts[i * 7 + 5] = ch.texScale.x;
        characterVerts[i * 7 + 6] = ch.texScale.y;

        // now advance cursors for next glyph (note that advance is number of
        // 1/64 pixels)
        x += (ch.advance >> 6) *
             scale; // bitshift by 6 to get value in pixels (2^6 = 64)
    }

    glBindBuffer(GL_ARRAY_BUFFER, renderer->characterBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 7 * text.length(),
                 characterVerts, GL_DYNAMIC_DRAW);

    delete[] characterVerts;

    glm::mat4 projection =
        glm::ortho(0.0f, viewportWidth, 0.0f, viewportHeight);

    // This is not in the learnopengl guide but it is VERY important
    // I'm surprised I missed it but honestly... not so much. I'm an idiot
    glBindVertexArray(renderer->vertexArray);

    // render glyph texture over quad
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, fontTexture);

    glUseProgram(renderer->fontShader->shaderProgram);
    renderer->fontShader->applyUniforms({
        { "projection", projection },
        { "color", color },
        { "fontTexture", 0 },
    });

    glDrawArraysInstanced(GL_TRIANGLES, 0, 6, text.length());
    glBindTexture(GL_TEXTURE_2D, 0);
}

float FontFace::calcTextWidth(std::string text, float scale) {
    float x = 0;
    // iterate through all characters
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char c = text[i];
        Character ch = this->characters[c];

        x += (ch.advance >> 6) * scale;
    }

    return x;
}

unsigned int FontFace::height() { return _height; }