#pragma once

#include <variant>

namespace graphics::gl {

class Texture;
class Texture3D;
class CubeMapTexture;

using TextureVariant = std::variant<std::nullptr_t, Texture*, Texture3D*, CubeMapTexture*>;

struct RenderOptions {
    bool depthTest : 1 = false;
    bool depthMask : 1 = false;
    bool blending : 1 = false;
    enum { NeitherFace, BackFace, FrontFace } cullFace : 2;
    bool multisampling : 1 = false;
    bool outline: 1 = false;

    TextureVariant textures[16];
};

}