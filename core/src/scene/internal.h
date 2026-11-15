#pragma once

#include <memory>
#include <optional>

namespace graphics::gl {
class RenderContext;
class CubeMapTexture;
} // namespace graphics::gl

namespace scene::internal {
extern std::shared_ptr<graphics::gl::CubeMapTexture> skyboxTexture;
extern std::optional<graphics::gl::RenderContext> renderContext;
} // namespace scene::internal