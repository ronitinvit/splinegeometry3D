#pragma once

#include <glad/glad.h>
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <string>

namespace spline_studio {

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    bool LoadFromFiles(
        const std::string& vertexPath,
        const std::string& fragmentPath,
        std::string& errorMessage);

    void Bind() const;
    static void Unbind();
    void Destroy();

    void SetMat4(const char* name, const glm::mat4& value) const;
    void SetVec4(const char* name, const glm::vec4& value) const;
    void SetInt(const char* name, int value) const;
    void SetFloat(const char* name, float value) const;

    bool IsValid() const { return m_programId != 0; }

private:
    static bool CompileStage(
        GLenum stage,
        const std::string& source,
        const std::string& sourcePath,
        GLuint& outShaderId,
        std::string& errorMessage);

    GLuint m_programId = 0;
};

}  // namespace spline_studio

