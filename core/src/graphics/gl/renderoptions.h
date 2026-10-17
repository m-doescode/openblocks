#pragma once

namespace graphics::gl {

struct RenderOptions {
    bool depthTest : 1 = false;
    bool depthMask : 1 = false;
    bool blending : 1 = false;
    enum { NeitherFace, BackFace, FrontFace } cullFace : 2;
    bool multisampling : 1 = false;

    // TODO: textures
};

}