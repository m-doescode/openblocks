#pragma once

#include <memory>

#include "objectmodel/macro.h"
#include "objects/base/instance.h"

class Humanoid : public Instance {
    INSTANCE_HEADER

public:
    ~Humanoid() = default;

    float walkSpeed = 16.f;

    void OnParentUpdated(nullable std::shared_ptr<Instance> oldParent,
                         nullable std::shared_ptr<Instance> newParent) override;

    static inline std::shared_ptr<Humanoid> New() {
        return new_instance<Humanoid>();
    };
};