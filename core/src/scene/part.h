#pragma once

#include <memory>

class DataModel;

namespace scene::internal {
void setupParts();
void finishParts();
void renderParts(const std::shared_ptr<DataModel>&);
} // namespace scene::internal