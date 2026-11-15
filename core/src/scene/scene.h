#pragma once

#include <memory>
#include <optional>

#include <glm/glm.hpp>

#include "graphics/gl/rendercontext.h"

class DataModel;

namespace graphics::gl {
class RenderContext;
class CubeMapTexture;
} // namespace graphics::gl

namespace scene::internal {
extern std::shared_ptr<graphics::gl::CubeMapTexture> skyboxTexture;
extern std::optional<graphics::gl::RenderContext> renderContext;
} // namespace scene::internal

namespace scene {
void setup(int width, int height);
void finish();
void render(const std::shared_ptr<DataModel>& root);
void setViewport(int width, int height);
void setShowDebugStats(bool shown);

// Immediate draw calls
void drawRect(glm::ivec2 pos, glm::ivec2 size, glm::vec4 fill,
              glm::vec4 outline = {}, int outlineThickness = 1);

} // namespace scene
