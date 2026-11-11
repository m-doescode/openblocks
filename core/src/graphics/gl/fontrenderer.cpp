#include <freetype/freetype.h>
#include <freetype/ftbitmap.h>
#include <freetype/ftstroke.h>
#include <glm/ext/matrix_clip_space.hpp>

#include "asset/asset.h"
#include "fontrenderer.h"
#include "graphics/gl/shaderprogram.h"
#include "logger.h"
#include "panic.h"

using namespace graphics::gl;

// TODO: Refactor this:
// Split Font out into FontFace, which also specifies scale and stroke, because
//  each configuration requires its own set of textures and loading
//      => Adding onto this, having a quick and easy way to automatically
//          create font faces as needed directly from the font object would
//          be nice
// Don't store each character as its own texture, use a 2d texture array sized
//  by 1em
// Don't render each character one by one, use a vertex array and VBO just like
//  in atlastextrenderer

FontRenderer::FontRenderer(RenderContext& renderContext)
    : renderContext(&renderContext) {
    // TODO: Maybe store this in a common location?
    if (FT_Error err = FT_Init_FreeType(&freetype)) {
        Logger::fatalError("Failed to initialize Freetype: [{}]", err);
        panic();
    }

    fontShader =
        new ShaderProgram("assets/shaders/font.vs", "assets/shaders/font.fs");

    // Set up buffer
    glGenVertexArrays(1, &textVAO);
    glBindVertexArray(textVAO);

    glGenBuffers(1, &textVBO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);

    // Dynamic, because we update the vertices often           V~~~~~~~~~~~~~~
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

FontRenderer::~FontRenderer() {
    delete fontShader;

    if (FT_Error err = FT_Done_FreeType(freetype)) {
        Logger::fatalError("Failed to free Freetype: [{}]", err);
        panic();
    }

    glDeleteBuffers(1, &textVBO);
    glDeleteVertexArrays(1, &textVAO);
}

static void loadCharTexture(FT_Face& face, FT_BitmapGlyph& glyph_bitmap,
                            Font::Character& character) {
    // Generate texture
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, glyph_bitmap->bitmap.width,
                 glyph_bitmap->bitmap.rows, 0, GL_RED, GL_UNSIGNED_BYTE,
                 glyph_bitmap->bitmap.buffer);
    // set texture options
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // now store character for later use
    character.ID = texture;
    character.size =
        glm::ivec2(glyph_bitmap->bitmap.width, glyph_bitmap->bitmap.rows);
    character.bearing = glm::ivec2(glyph_bitmap->left, glyph_bitmap->top);
    character.advance = (unsigned int)face->glyph->advance.x;
}

Font::Font(FontRenderer& renderer, std::string fontFile) : renderer(&renderer) {
    std::string fontPath = asset::resolvePath(fontFile);

    FT_Face face;
    if (FT_Error err =
            FT_New_Face(renderer.freetype, fontPath.c_str(), 0, &face)) {
        Logger::fatalError("Failed to create font '{}': [{}]", fontFile, err);
        panic();
    }

    FT_Set_Pixel_Sizes(face, 0, 16);
    this->height = face->size->metrics.y_ppem;

    FT_Stroker stroker;
    FT_Stroker_New(renderer.freetype, &stroker);
    FT_Stroker_Set(stroker, 2 * 64, FT_STROKER_LINECAP_ROUND,
                   FT_STROKER_LINEJOIN_ROUND, 0);

    // Load each glyph
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (unsigned char c = 0; c < 128; c++) {
        // load character glyph
        if (FT_Error err = FT_Load_Char(face, c, FT_LOAD_DEFAULT)) {
            Logger::error("Failed to load glyph {} in font '{}': [{}]", c,
                          fontFile, err);
            continue;
        }

        FT_Glyph glyph;
        FT_BitmapGlyph glyph_bitmap;

        Character character;

        // Render base
        FT_Get_Glyph(face->glyph, &glyph);
        FT_Glyph_To_Bitmap(&glyph, FT_RENDER_MODE_NORMAL, nullptr, true);
        glyph_bitmap = (FT_BitmapGlyph)glyph;

        loadCharTexture(face, glyph_bitmap, character);
        this->characters[c] = character;
        FT_Done_Glyph(glyph);
        // Not necessary to call Bitmap_Done because the bitmap is owned by the
        // glyph

        // Render stroked
        // https://stackoverflow.com/a/28078293/16255372
        FT_Get_Glyph(face->glyph, &glyph);
        FT_Glyph_StrokeBorder(&glyph, stroker, false, true);
        FT_Glyph_To_Bitmap(&glyph, FT_RENDER_MODE_NORMAL, nullptr, true);
        glyph_bitmap = reinterpret_cast<FT_BitmapGlyph>(glyph);

        loadCharTexture(face, glyph_bitmap, character);
        this->strokeCharacters[c] = character;
        FT_Done_Glyph(glyph);
    }

    FT_Stroker_Done(stroker);
    FT_Done_Face(face);
}

Font::~Font() {
    for (auto set : { characters, strokeCharacters }) {
        for (int i = 0; i < 128; i++) {
            glDeleteTextures(1, &set[i].ID);
        }
    }
}

void Font::drawText(std::string text, float x, float y, float scale,
                    glm::vec3 color, bool drawStroke) {
    // activate corresponding render state
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA,
                GL_ONE_MINUS_SRC_ALPHA); // TODO: Figure out why when changed to
                                         // GL_ONE this causes graphical errors

    auto viewportWidth = renderer->renderContext->viewport().x,
         viewportHeight = renderer->renderContext->viewport().y;

    glm::mat4 projection =
        glm::ortho(0.0f, viewportWidth, 0.0f, viewportHeight);

    // This is not in the learnopengl guide but it is VERY important
    // I'm surprised I missed it but honestly... not so much. I'm an idiot
    glBindVertexArray(renderer->textVAO);

    // iterate through all characters
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char c = text[i];
        Character ch =
            drawStroke ? this->strokeCharacters[c] : this->characters[c];

        float xpos = x + ch.bearing.x * scale;
        float ypos = viewportHeight - y - this->height -
                     (ch.size.y - ch.bearing.y) * scale;

        float w = ch.size.x * scale;
        float h = ch.size.y * scale;
        // render glyph texture over quad
        glBindTexture(GL_TEXTURE_2D, ch.ID);

        float vertices[6][4] = { { xpos, ypos + h, 0.0f, 0.0f },
                                 { xpos, ypos, 0.0f, 1.0f },
                                 { xpos + w, ypos, 1.0f, 1.0f },

                                 { xpos, ypos + h, 0.0f, 0.0f },
                                 { xpos + w, ypos, 1.0f, 1.0f },
                                 { xpos + w, ypos + h, 1.0f, 0.0f } };
        // render glyph texture over quad
        glBindTexture(GL_TEXTURE_2D, ch.ID);
        // update content of VBO memory
        glBindBuffer(GL_ARRAY_BUFFER, renderer->textVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glUseProgram(renderer->fontShader->shaderProgram);
        renderer->fontShader->applyUniforms({
            { "projection", projection },
            { "textColor", color },
            { "text", 0 },
            // { "scale", scale },
        });

        // render quad
        glDrawArrays(GL_TRIANGLES, 0, 6);
        // now advance cursors for next glyph (note that advance is number of
        // 1/64 pixels)
        x += (ch.advance >> 6) *
             scale; // bitshift by 6 to get value in pixels (2^6 = 64)
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}

float Font::calcTextWidth(std::string text, float scale, bool stroke) {
    float x = 0;
    // iterate through all characters
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char c = text[i];
        Character ch = stroke ? this->strokeCharacters[c] : this->characters[c];

        x += (ch.advance >> 6) * scale;
    }

    return x;
}