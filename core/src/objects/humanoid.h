#pragma once

#include <memory>

#include "objectmodel/macro.h"
#include "objects/base/instance.h"

class Humanoid : public Instance {
    INSTANCE_HEADER

public:
    ~Humanoid() = default;

    static inline std::shared_ptr<Humanoid> New() {
        return new_instance<Humanoid>();
    };
};