#pragma once

#include <memory>

class DataModel;

namespace scene::internal {
void setUpHandles();
void finishHandles();
void renderHandles(const std::shared_ptr<DataModel>&);
}