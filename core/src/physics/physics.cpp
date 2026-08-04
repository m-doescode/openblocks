#include "logger.h"
#include "physics.h"
#include "physics/impl/jolt/physics.h"

using namespace physics;
using namespace physics::jolt;

static bool inited = false;

void physics::init() {
    if (inited) {
        Logger::fatalError("Tried to init physics system twice");
        return;
    }
    inited = true;

    jolt::init();
}

void physics::deinit() {
    if (!inited) {
        Logger::fatalError("Tried to deinit physics system even though it was "
                           "not inited");
        return;
    }
    inited = false;

    jolt::deinit();
}