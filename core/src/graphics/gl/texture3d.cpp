#include <glad/gl.h>
#include <stb_image.h>

#include "asset/asset.h"
#include "logger.h"
#include "panic.h"
#include "texture3d.h"

using namespace graphics::gl;

Texture3D::Texture3D(std::string path, unsigned tileWidth,
                     unsigned tileHeight, unsigned tileCount) {
    glGenTextures(1, &this->textureId);
    glBindTexture(GL_TEXTURE_2D_ARRAY, this->textureId);

    // Wrapping
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_R, GL_REPEAT);

    // Interpolation
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // stbi_set_flip_vertically_on_load(true);
    int width, height, nrChannels;
    unsigned char* data = stbi_load(asset::resolvePath(path).c_str(),
                                    &width, &height, &nrChannels, 0);

    if (!data) {
        Logger::fatalError("Failed to load texture '{}'", path);
        panic();
    }

    unsigned format;
    if (nrChannels == 3)
        format = GL_RGB;
    else if (nrChannels == 4)
        format = GL_RGBA;
    else {
        Logger::fatalError("Could not deduce format of texture at {}", path);
        panic();
    }

    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, format, tileWidth, tileHeight,
                 /* no of layers= */ tileCount, 0, format, GL_UNSIGNED_BYTE,
                 data);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);

    stbi_image_free(data);
}

Texture3D::~Texture3D() { glDeleteTextures(1, &this->textureId); }