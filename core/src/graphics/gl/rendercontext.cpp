#include <glad/gl.h>
#include <glm/glm.hpp>

#include "rendercontext.h"

using namespace graphics::gl;

static RenderOptions previousRenderOptions;

static void glSet(GLenum cap, GLboolean value) {
    value ? glEnable(cap) : glDisable(cap);
}

void RenderContext::applyRenderOptions(const RenderOptions& renderOptions) {
    glSet(GL_DEPTH_TEST, renderOptions.depthTest);
    glDepthMask(renderOptions.depthMask);
    glSet(GL_BLEND, renderOptions.blending);
    glSet(GL_MULTISAMPLE, renderOptions.multisampling);

    switch (renderOptions.cullFace) {
    case RenderOptions::NeitherFace:
        glSet(GL_CULL_FACE, false);
        break;
    case RenderOptions::BackFace:
        glSet(GL_CULL_FACE, true);
        glCullFace(GL_BACK);
        break;
    case RenderOptions::FrontFace:
        glSet(GL_CULL_FACE, true);
        glCullFace(GL_FRONT);
        break;
    }

    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    previousRenderOptions = renderOptions;
}

void RenderContext::setViewport(glm::vec2 viewport) {
    glViewport(0, 0, viewport.x, viewport.y);
}