#include <glad/gl.h>
#include <stb_image.h>

#include "asset/asset.h"
#include "logger.h"
#include "panic.h"
#include "texture.h"

using namespace graphics::gl;

Texture::Texture(std::string path, bool mipMaps, FilteringMode filtering) {
    glGenTextures(1, &this->textureId);
    glBindTexture(GL_TEXTURE_2D, this->textureId);

    // Wrapping
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Interpolation
    if (mipMaps)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                        filtering == FilteringMode::Linear
                            ? GL_LINEAR_MIPMAP_LINEAR
                            : GL_LINEAR_MIPMAP_NEAREST);
    else
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                        filtering == FilteringMode::Linear ? GL_LINEAR
                                                           : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                    filtering == FilteringMode::Linear ? GL_LINEAR
                                                       : GL_NEAREST);

    // stbi_set_flip_vertically_on_load(true);
    int width, height, nrChannels;
    unsigned char* data = stbi_load(asset::resolvePath(path).c_str(), &width,
                                    &height, &nrChannels, 0);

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

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
                 GL_UNSIGNED_BYTE, data);
    if (mipMaps) glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);
}

Texture::~Texture() { glDeleteTextures(1, &this->textureId); }