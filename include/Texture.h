#pragma once

#include <glad/glad.h>
#include <string>

namespace spline_studio {

class Texture {
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    /// Loads a PNG or JPEG texture from disk using stb_image.
    /// Properly configures RGB/RGBA internal formats, wrapping, filtering, and mipmaps.
    bool LoadFromFile(const std::string& filePath, std::string& errorMessage);

    void Bind(GLuint slot = 0) const;
    static void Unbind(GLuint slot = 0);
    void Destroy();

    bool IsValid() const { return m_textureId != 0; }
    GLuint Id() const { return m_textureId; }
    int Width() const { return m_width; }
    int Height() const { return m_height; }
    int Channels() const { return m_channels; }
    const std::string& FilePath() const { return m_filePath; }

private:
    GLuint m_textureId = 0;
    int m_width = 0;
    int m_height = 0;
    int m_channels = 0;
    std::string m_filePath;
};

}  // namespace spline_studio

