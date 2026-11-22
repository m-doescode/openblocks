#pragma once

#include <memory>

#include "objects/base/instance.h"
#include "objects/joint/rigidjoint.h"

class Motor6D : public RigidJoint {
    INSTANCE_HEADER

    void onUpdated(std::string);

    // void OnPhysicsStep(float deltaTime) override;
    // bool isDrivenJoint() override;

public:
    ~Motor6D();

    float currentAngle = 0;
    float desiredAngle = 0;
    float maxVelocity = 0.1;

    static inline std::shared_ptr<Motor6D> New() {
        return new_instance<Motor6D>();
    };
    static inline std::shared_ptr<Instance> Create() {
        return new_instance<Motor6D>();
    };
};