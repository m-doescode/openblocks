#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>

#include "shapes.h"

JPH::Ref<JPH::Shape> physics::jolt::createWedgeShape() {
    JPH::Array<JPH::Vec3> wedgeVerts;
    wedgeVerts.push_back({ -1, -1, -1 });
    wedgeVerts.push_back({ 1, -1, -1 });
    wedgeVerts.push_back({ -1, -1, 1 });
    wedgeVerts.push_back({ 1, -1, 1 });
    wedgeVerts.push_back({ 1, 1, 1 });
    wedgeVerts.push_back({ -1, 1, 1 });
    // // Invisible bevel to avoid phasing
    // wedgeVerts.push_back({1, 1, 0.9});
    // wedgeVerts.push_back({0, 1, 0.9});

    return JPH::ConvexHullShapeSettings(wedgeVerts).Create().Get();
}
