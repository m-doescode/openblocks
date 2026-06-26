#pragma once

#include <fstream>

#include "analysis.h"

namespace object {

void writeCodeForClass(std::ofstream& out, std::string headerPath,
                       ClassAnalysis& state);

}