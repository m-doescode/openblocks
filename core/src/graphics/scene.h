#pragma once

#include <glm/glm.hpp>

namespace scene {
void setup(int width, int height);
void finish();
void render();
void setViewport(int width, int height);
void setShowDebugStats(bool shown);

// Immediate draw calls
void drawRect(glm::vec2 pos, glm::vec2 size, glm::vec4 fill, glm::vec4 outline = {}, int outlineThickness = 0);
} // namespace scene