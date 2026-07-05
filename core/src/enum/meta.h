#pragma once

#include <map>

#include "types/enum.h"
#include "utils.h"

extern Lazy<std::map<std::string, const Enum*>> ENUM_MAP;