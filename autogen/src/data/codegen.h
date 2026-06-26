#pragma once

#include <fstream>

#include "analysis.h"

namespace data {

void writeCodeForClass(std::ofstream& out, std::string headerPath,
                       ClassAnalysis& state);

}