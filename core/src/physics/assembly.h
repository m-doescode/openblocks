#pragma once

#include <memory>

class BasePart;

namespace physics {
class PhysicsWorld;

class PhysicsAssembly : public std::enable_shared_from_this<PhysicsAssembly> {
protected:
    void setAssembly(std::shared_ptr<BasePart>,
                     std::shared_ptr<physics::PhysicsAssembly>);

public:
    virtual ~PhysicsAssembly() = default;

    bool ignoredFromRaycast = false;

    virtual physics::PhysicsWorld& world() = 0;

    virtual void rebuild() = 0;

    // Constraints
    virtual void setKeepUpright(bool) = 0;
    virtual bool keepUpright() = 0;
};
} // namespace physics