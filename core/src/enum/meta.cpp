#include <map>

#include "enum/part.h"
#include "enum/surface.h"
#include "meta.h"
#include "types/enummeta.h"
#include "util/utils.h"

template <typename... E> std::map<std::string, const Enum*> make_enum_map() {
    std::map<std::string, const Enum*> map;
    ((map[enum_type_of_t<E>().value.InternalType()->name] =
                  &enum_type_of_t<E>().value),
     ...);
    return map;
}

Lazy<std::map<std::string, const Enum*>> ENUM_MAP =
            LAZY((make_enum_map<PartType, SurfaceType, NormalId>()));