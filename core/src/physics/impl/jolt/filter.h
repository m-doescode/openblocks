#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/SimShapeFilter.h>

namespace physics::jolt {
class BroadPhaseLayerInterface : public JPH::BroadPhaseLayerInterface {
    JPH::uint GetNumBroadPhaseLayers() const override;
    JPH::BroadPhaseLayer
    GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override;
#ifndef NO_JPH_LAYER_NAME
    const char*
    GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override;
#endif
};

class ObjectBroadPhaseFilter : public JPH::ObjectVsBroadPhaseLayerFilter {
    bool ShouldCollide(JPH::ObjectLayer inLayer1,
                       JPH::BroadPhaseLayer inLayer2) const override;
};

class ObjectLayerPairFilter : public JPH::ObjectLayerPairFilter {
    bool ShouldCollide(JPH::ObjectLayer inLayer1,
                       JPH::ObjectLayer inLayer2) const override;
};

class SimShapeFilter : public JPH::SimShapeFilter {
    bool
    ShouldCollide(const JPH::Body& inBody1, const JPH::Shape* inShape1,
                  const JPH::SubShapeID& inSubShapeIDOfShape1,
                  const JPH::Body& inBody2, const JPH::Shape* inShape2,
                  const JPH::SubShapeID& inSubShapeIDOfShape2) const override;
};
} // namespace physics::jolt