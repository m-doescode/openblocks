#pragma once

#include <map>
#include <string>
#include <vector>

#include <clang-c/Index.h>

namespace enum_ {

struct EnumEntry {
    std::string name;
    int value;
};

struct EnumAnalysis {
    std::string name;
    std::vector<EnumEntry> entries;
};

struct AnalysisState {
    std::map<std::string, EnumAnalysis> classes;
};

bool analyzeClasses(CXCursor cursor, std::string srcRoot, AnalysisState* state);

} // namespace enum_