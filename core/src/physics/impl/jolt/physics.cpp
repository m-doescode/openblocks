#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/Memory.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/RegisterTypes.h>

#include "physics.h"
#include "physics/impl/jolt/shapes.h"

JPH::TempAllocator* physics::jolt::allocator;
JPH::JobSystem* physics::jolt::jobSystem;

void physics::jolt::init() {
    JPH::RegisterDefaultAllocator();
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();

    allocator = new JPH::TempAllocatorImpl(10 * 1024 * 1024);
    jobSystem = new JPH::JobSystemThreadPool(
                JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers,
                std::thread::hardware_concurrency() - 1);
}

void physics::jolt::deinit() {
    delete allocator;
    delete jobSystem;
    JPH::UnregisterTypes();
    delete JPH::Factory::sInstance;
    JPH::Factory::sInstance = nullptr;
}