#include <glad/gl.h>
#include <glm/ext/matrix_clip_space.hpp>

#include "atlastextrenderer.h"
#include "graphics/gl/rendercontext.h"
#include "graphics/gl/shaderprogram.h"
#include "graphics/gl/texture.h"
#include "util/views.h"

using namespace graphics::gl;

// clang-format off
#define VERTS_OF_RECT(_X0, _Y0, _X1, _Y1, _Z, _TX1, _TY1) \
        _X0, _Y0, _Z, 0, 0, \
        _X1, _Y0, _Z, _TX1, 0, \
        _X1, _Y1, _Z, _TX1, _TY1, \
                      \
        _X0, _Y0, _Z, 0, 0, \
        _X0, _Y1, _Z, 0, _TY1, \
        _X1, _Y1, _Z, _TX1, _TY1,
// clang-format on

AtlasTextRenderer::AtlasTextRenderer(RenderContext& renderContext,
                                     Texture& fontAtlas, const Layout& layout)
    : renderContext(&renderContext), fontAtlas(&fontAtlas), layout(layout) {
    atlasFontShader = new ShaderProgram("assets/shaders/debug/debugfont.vs",
                                        "assets/shaders/debug/debugfont.fs");
    glGenBuffers(1, &shapeBuffer);
    glGenBuffers(1, &characterBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, shapeBuffer);

    float shapeVerts[] = { VERTS_OF_RECT(
        0, 0, static_cast<float>(layout.charWidth),
        static_cast<float>(layout.charHeight), 0,
        static_cast<float>(layout.charWidth) / layout.atlasWidth,
        static_cast<float>(layout.charHeight) / layout.atlasHeight) };

    glBufferData(GL_ARRAY_BUFFER, sizeof(shapeVerts), shapeVerts,
                 GL_STATIC_DRAW);

    glGenVertexArrays(1, &vertexArray);
    glBindVertexArray(vertexArray);

    // aPos - Shape vertex position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(0);

    // aTex - Tex coords [0,1]
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
                          reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, characterBuffer);

    // aOff - Per-character offset
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    // aAtlasPos - Texture coordinates in-atlas
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          reinterpret_cast<void*>(2 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribDivisor(3, 1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

AtlasTextRenderer::~AtlasTextRenderer() {
    // renderContext is not ours
    // fontAtlas is not ours
    delete atlasFontShader;
}

void AtlasTextRenderer::drawString(std::string str, int x, int y, float scale) {
    // Generate vertices for character buffer
    float* characterVerts = new float[4 * str.length()];

    for (auto [i, c] : util::enumerated(str)) {
        characterVerts[i * 4 + 0] = x + i * layout.charWidth * scale;
        characterVerts[i * 4 + 1] = y;

        c -= 32;
        float ax = c % layout.atlasColumns;
        float ay = (int)(c / layout.atlasColumns);
        characterVerts[i * 4 + 2] = ax / layout.atlasColumns;
        characterVerts[i * 4 + 3] = ay / layout.atlasRows;
    }

    glBindBuffer(GL_ARRAY_BUFFER, characterBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 4 * str.length(),
                 characterVerts, GL_DYNAMIC_DRAW);

    delete[] characterVerts;

    glm::mat4 projection =
        glm::ortho(0.f, renderContext->viewport().x,
                   renderContext->viewport().y, 0.f, -1.f, 1.f);

    // clang-format off
    glUseProgram(atlasFontShader->shaderProgram);
    atlasFontShader->applyUniforms({
        { "projection", projection },
        { "fontTexture", 0 },
        { "scale", scale },
    });
    RenderContext::applyRenderOptions({
        .depthTest = true,
        .depthMask = false,
        .blending = true,
        .cullFace = graphics::gl::RenderOptions::NeitherFace,
        .multisampling = true,
        .textures = { fontAtlas, },
    });
    // clang-format on

    glBindVertexArray(vertexArray);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 6, str.length());
}