#pragma once

#include <memory>

#include "objects/part/basepart.h"

namespace physics {
struct PhysicsTest {
    inline static std::shared_ptr<PartPhysicsHandle> handleOfPart(std::shared_ptr<BasePart> part) {
        return part.physicsHandle();
    }
};
} // namespace physics