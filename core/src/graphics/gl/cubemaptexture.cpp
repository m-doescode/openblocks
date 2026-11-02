#include <glad/gl.h>
#include <stb_image.h>

#include "asset/asset.h"
#include "cubemaptexture.h"
#include "logger.h"
#include "panic.h"

using namespace graphics::gl;

CubeMapTexture::CubeMapTexture(std::array<std::string, 6> faces) {
    glGenTextures(1, &this->textureId);
    glBindTexture(GL_TEXTURE_CUBE_MAP, this->textureId);

    // stbi_set_flip_vertically_on_load(true);
    for (unsigned int i = 0; i < faces.size(); i++) {
        int width, height, nrChannels;
        unsigned char* data = stbi_load(asset::resolvePath(faces[i]).c_str(),
                                        &width, &height, &nrChannels, 0);

        if (!data) {
            Logger::fatalError("Failed to load texture '{}'", faces[i]);
            panic();
        }

        unsigned format;
        if (nrChannels == 3)
            format = GL_RGB;
        else if (nrChannels == 4)
            format = GL_RGBA;
        else {
            Logger::fatalError("Could not deduce format of texture at {}",
                               faces[i]);
            panic();
        }

        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, width,
                     height, 0, format, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }

    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

    // Wrapping
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    // Interpolation
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

CubeMapTexture::~CubeMapTexture() { glDeleteTextures(1, &this->textureId); }