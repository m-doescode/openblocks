#pragma once

#include <memory>

#include <glm/glm.hpp>

class DataModel;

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
