#pragma once

#include <memory>

#include "objects/base/instance.h"
#include "objects/joint/jointinstance.h"

class RotateV : public JointInstance {
    INSTANCE_HEADER

    inline void onBecomeValid() override {};
    inline void onBecomeInvalid() override {};

public:
    ~RotateV();

    void OnPartParamsUpdated() override;

    static inline std::shared_ptr<RotateV> New() {
        return new_instance<RotateV>();
    };
    static inline std::shared_ptr<Instance> Create() {
        return new_instance<RotateV>();
    };
};