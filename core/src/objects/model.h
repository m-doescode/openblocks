#pragma once

#include <memory>

#include "objectmodel/macro.h"
#include "objects/base/instance.h"
#include "objects/pvinstance.h"

// Group object for Parts

class Model : public PVInstance {
    INSTANCE_HEADER

public:
    ~Model();

    static inline std::shared_ptr<Model> New() {
        return new_instance<Model>();
    };
    static inline std::shared_ptr<Instance> Create() {
        return new_instance<Model>();
    };
};