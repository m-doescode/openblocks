#include "datatypes/enum.h"

static std::pair<int, std::string> __values_PartType[] = {
    { 0, "Ball" },
    { 1, "Block" },
    { 2, "Cylinder" },
};

static _EnumData __data_PartType = {
    "PartType",
    __values_PartType,
    3
};

namespace EnumType {
    extern const Enum PartType(&__data_PartType);
}

