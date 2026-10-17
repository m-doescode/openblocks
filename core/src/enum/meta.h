#pragma once

#include <map>

#include "types/enum.h"
#include "util/lazy.h"

extern Lazy<std::map<std::string, const Enum*>> ENUM_MAP;