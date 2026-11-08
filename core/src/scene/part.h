#pragma once

#include <memory>
#include "graphics/gl/rendercontext.h"

class DataModel;

namespace scene::internal {
void setupParts(graphics::gl::RenderContext&);
void finishParts();
void renderParts(graphics::gl::RenderContext&, const std::shared_ptr<DataModel>&);
} // namespace scene::internal