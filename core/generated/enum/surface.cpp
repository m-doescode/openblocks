#include "datatypes/enum.h"

static std::pair<int, std::string> __values_NormalId[] = {
    { 0, "Right" },
    { 1, "Top" },
    { 2, "Back" },
    { 3, "Left" },
    { 4, "Bottom" },
    { 5, "Front" },
};

static _EnumData __data_NormalId = {
    "NormalId",
    __values_NormalId,
    6
};

namespace EnumType {
    extern const Enum NormalId(&__data_NormalId);
}

#include "datatypes/enum.h"

static std::pair<int, std::string> __values_SurfaceType[] = {
    { 0, "Smooth" },
    { 1, "Glue" },
    { 2, "Weld" },
    { 3, "Studs" },
    { 4, "Inlet" },
    { 5, "Universal" },
    { 6, "Hinge" },
    { 7, "Motor" },
};

static _EnumData __data_SurfaceType = {
    "SurfaceType",
    __values_SurfaceType,
    8
};

namespace EnumType {
    extern const Enum SurfaceType(&__data_SurfaceType);
}

