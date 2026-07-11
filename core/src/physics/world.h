#pragma once

#include <memory>

class BasePart;

namespace physics {
class PhysicsWorld {
public:
    virtual ~PhysicsWorld() = default;

    static std::shared_ptr<PhysicsWorld> create();

    virtual void Step(float deltaTime) = 0;

    /** Marks an assembly as dirty, it will be rebuilt next tick */
    virtual void MarkAssemblyDirty(std::shared_ptr<BasePart>) = 0;
};
} // namespace physics