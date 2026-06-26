#pragma once

#include <memory>

#include "objects/base/instance.h"
#include "objects/joint/jointinstance.h"

class Snap : public JointInstance {
    INSTANCE_HEADER

    virtual void buildJoint() override;

public:
    ~Snap();

    static inline std::shared_ptr<Snap> New() { return new_instance<Snap>(); };
    static inline std::shared_ptr<Instance> Create() {
        return new_instance<Snap>();
    };
};