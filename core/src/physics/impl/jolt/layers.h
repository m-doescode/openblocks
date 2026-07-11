#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>

namespace physics::jolt {
namespace Layers {
    constexpr JPH::ObjectLayer DYNAMIC = 0;
    constexpr JPH::ObjectLayer ANCHORED = 1;
    constexpr JPH::uint NUM_LAYERS = 2;
}; // namespace Layers

namespace BPLayers {
    constexpr JPH::BroadPhaseLayer ANCHORED(0);
    constexpr JPH::BroadPhaseLayer DYNAMIC(1);
    constexpr JPH::uint NUM_LAYERS(2);
}; // namespace BPLayers
} // namespace physics::jolt