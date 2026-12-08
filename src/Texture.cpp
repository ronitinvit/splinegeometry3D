#include "Texture.h"

#include <stb_image.h>

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace spline_studio {

namespace {

bool HasSupportedImageExtension(const std::string& path) {
    std::string ext = std::filesystem::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg";
}

}  // namespace

Texture::~Texture() {
    Destroy();
}

Texture::Texture(Texture&& other) noexcept
    : m_textureId(other.m_textureId),
      m_width(other.m_width),
      m_height(other.m_height),
      m_channels(other.m_channels),
      m_filePath(std::move(other.m_filePath)) {
    other.m_textureId = 0;
    other.m_width = 0;
    other.m_height = 0;
    other.m_channels = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        Destroy();
        m_textureId = other.m_textureId;
        m_width = other.m_width;
        m_height = other.m_height;
        m_channels = other.m_channels;
        m_filePath = std::move(other.m_filePath);
        other.m_textureId = 0;
        other.m_width = 0;
        other.m_height = 0;
        other.m_channels = 0;
    }
    return *this;
}

bool Texture::LoadFromFile(const std::string& filePath, std::string& errorMessage) {
    if (filePath.empty()) {
        errorMessage = "Texture file path is empty.";
        return false;
    }

    if (!std::filesystem::exists(filePath)) {
        errorMessage = "Texture file does not exist: " + filePath;
        return false;
    }

    if (!HasSupportedImageExtension(filePath)) {
        errorMessage = "Unsupported texture format (expected .png, .jpg, or .jpeg): " + filePath;
        return false;
    }

    // Flip vertically so image top maps to V=1 and bottom maps to V=0 in OpenGL.
    stbi_set_flip_vertically_on_load(1);

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(filePath.c_str(), &width, &height, &channels, 0);
    if (!pixels) {
        const char* reason = stbi_failure_reason();
        errorMessage = "Failed to decode texture '" + filePath + "': " +
                       (reason ? reason : "unknown image error");
        return false;
    }

    // Convert 1- or 2-channel grayscale images to RGB so shader sampling behaves uniformly.
    if (channels != 3 && channels != 4) {
        stbi_image_free(pixels);
        pixels = stbi_load(filePath.c_str(), &width, &height, &channels, STBI_rgb);
        channels = 3;
        if (!pixels) {
            const char* reason = stbi_failure_reason();
            errorMessage = "Failed to convert grayscale texture '" + filePath + "': " +
                           (reason ? reason : "unknown error");
            return false;
        }
    }

    const GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;
    const GLint internalFormat = (channels == 4) ? GL_RGBA8 : GL_RGB8;

    GLuint newTex = 0;
    glGenTextures(1, &newTex);
    glBindTexture(GL_TEXTURE_2D, newTex);

    // Avoid row-alignment skew for 3-channel RGB textures whose width is not divisible by 4.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);

    Destroy();
    m_textureId = newTex;
    m_width = width;
    m_height = height;
    m_channels = channels;
    m_filePath = filePath;
    return true;
}

void Texture::Bind(GLuint slot) const {
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, m_textureId);
}

void Texture::Unbind(GLuint slot) {
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::Destroy() {
    if (m_textureId != 0) {
        glDeleteTextures(1, &m_textureId);
        m_textureId = 0;
    }
    m_width = 0;
    m_height = 0;
    m_channels = 0;
    m_filePath.clear();
}

}  // namespace spline_studio

