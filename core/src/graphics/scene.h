#pragma once

namespace scene {
void setup(int width, int height);
void finish();
void render();
void setViewport(int width, int height);
void setShowDebugStats(bool shown);
} // namespace scene