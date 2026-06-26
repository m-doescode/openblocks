#pragma once

#include <memory>

#include "objects/base/instance.h"
#include "objects/joint/jointinstance.h"

class Rotate : public JointInstance {
    INSTANCE_HEADER

    virtual void buildJoint() override;

public:
    ~Rotate();

    static inline std::shared_ptr<Rotate> New() {
        return new_instance<Rotate>();
    };
    static inline std::shared_ptr<Instance> Create() {
        return new_instance<Rotate>();
    };
};