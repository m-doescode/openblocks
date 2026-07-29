#pragma once

#include <memory>

#include "objects/part/basepart.h"
#include "physics/assembly.h"

namespace physics {
struct PhysicsTest {
    inline static std::shared_ptr<physics::PhysicsAssembly> handleOfPart(std::shared_ptr<BasePart> part) {
        return part->physicsAssembly();
    }
};
} // namespace physics