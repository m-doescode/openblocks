#include <optional>

#include <glm/glm.hpp>

#include "graphics/gl/rendercontext.h"
#include "scene.h"

// For now
using namespace graphics::gl;

static std::optional<RenderContext> renderContext;

void scene::setup(int width, int height) {
    renderContext = std::make_optional<RenderContext>();
}

void scene::finish() {
    renderContext = {};
}

void scene::render() {
    
}

void scene::setViewport(int width, int height) {
    renderContext->setViewport({ width, height });
}

void scene::setShowDebugStats(bool shown) {}