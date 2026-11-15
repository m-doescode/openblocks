#pragma once

#include <memory>

class DataModel;

namespace scene::internal {
void setUpSelection();
void finishSelection();
void renderSelection(const std::shared_ptr<DataModel>&);
}