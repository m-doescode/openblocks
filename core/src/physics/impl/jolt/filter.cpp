#include "filter.h"
#include "layers.h"
#include "panic.h"

using namespace physics::jolt;

JPH::uint BroadPhaseLayerInterface::GetNumBroadPhaseLayers() const {
    return BPLayers::NUM_LAYERS;
}

JPH::BroadPhaseLayer
BroadPhaseLayerInterface::GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const {
    switch (inLayer) {
    case Layers::DYNAMIC:
        return BPLayers::DYNAMIC;
    case Layers::ANCHORED:
        return BPLayers::ANCHORED;
    default:
        panic();
    }
}

#ifndef NO_JPH_LAYER_NAME
const char* BroadPhaseLayerInterface::GetBroadPhaseLayerName(
            JPH::BroadPhaseLayer inLayer) const {
    using T = JPH::BroadPhaseLayer::Type;
    switch ((T)inLayer) {
    case (T)BPLayers::DYNAMIC:
        return "DYNAMIC";
    case (T)BPLayers::ANCHORED:
        return "ANCHORED";
    default:
        panic();
    }
}
#endif

bool ObjectBroadPhaseFilter::ShouldCollide(
            JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const {
    using T = JPH::BroadPhaseLayer::Type;
    switch ((T)inLayer2) {
    case (T)BPLayers::DYNAMIC:
        return true;
    case (T)BPLayers::ANCHORED:
        return true;
    default:
        panic();
    }
}

bool ObjectLayerPairFilter::ShouldCollide(JPH::ObjectLayer inLayer1,
                                          JPH::ObjectLayer inLayer2) const {
    switch (inLayer1) {
    case Layers::DYNAMIC:
        return true;
    case Layers::ANCHORED:
        // TODO: (tgr) Is this ever referenced/called or should it just be
        // false?
        return inLayer2 == Layers::DYNAMIC;
    default:
        panic();
    }
}