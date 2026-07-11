#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystem.h>
#include <Jolt/Core/TempAllocator.h>

namespace physics::jolt {
void init();
void deinit();

extern JPH::TempAllocator* allocator;
extern JPH::JobSystem* jobSystem;
} // namespace physics::jolt