#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

namespace physics::jolt {
JPH::Ref<JPH::Shape> createWedgeShape();
}; // namespace physics::jolt