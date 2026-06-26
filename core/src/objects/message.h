#pragma once

#include <memory>

#include "objectmodel/macro.h"
#include "objects/base/instance.h"

// Dims the player's screen and displays some centered text
class Message : public Instance {
    INSTANCE_HEADER

public:
    ~Message();

    std::string text;

    static inline std::shared_ptr<Message> New() {
        return new_instance<Message>();
    };
    static inline std::shared_ptr<Instance> Create() {
        return new_instance<Message>();
    };
};