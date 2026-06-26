#pragma once

#include <fstream>

#include "analysis.h"

namespace enum_ {

void writeCodeForClass(std::ofstream& out, std::string headerPath,
                       EnumAnalysis& state);

}