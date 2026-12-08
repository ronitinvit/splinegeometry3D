#include "Shader.h"

#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>
#include <vector>

namespace spline_studio {

namespace {

bool ReadTextFile(const std::string& path, std::string& outText, std::string& errorMessage) {
    std::ifstream file(path);
    if (!file.is_open()) {
        errorMessage = "Failed to open shader file: " + path;
        return false;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    if (file.bad()) {
        errorMessage = "Failed while reading shader file: " + path;
        return false;
    }
    outText = ss.str();
    return true;
}

}  // namespace

Shader::~Shader() {
    Destroy();
}

Shader::Shader(Shader&& other) noexcept : m_programId(other.m_programId) {
    other.m_programId = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        Destroy();
        m_programId = other.m_programId;
        other.m_programId = 0;
    }
    return *this;
}

bool Shader::CompileStage(
    GLenum stage,
    const std::string& source,
    const std::string& sourcePath,
    GLuint& outShaderId,
    std::string& errorMessage) {
    outShaderId = glCreateShader(stage);
    if (outShaderId == 0) {
        errorMessage = "glCreateShader failed for: " + sourcePath;
        return false;
    }

    const char* srcPtr = source.c_str();
    glShaderSource(outShaderId, 1, &srcPtr, nullptr);
    glCompileShader(outShaderId);

    GLint compiled = GL_FALSE;
    glGetShaderiv(outShaderId, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE) {
        GLint logLen = 0;
        glGetShaderiv(outShaderId, GL_INFO_LOG_LENGTH, &logLen);
        std::string infoLog(static_cast<std::size_t>(logLen > 1 ? logLen : 1), '\0');
        if (logLen > 1) {
            glGetShaderInfoLog(outShaderId, logLen, nullptr, infoLog.data());
        }
        glDeleteShader(outShaderId);
        outShaderId = 0;
        const char* stageName = (stage == GL_VERTEX_SHADER) ? "Vertex" : "Fragment";
        errorMessage = std::string(stageName) + " shader compilation error (" + sourcePath + "):\n" + infoLog;
        return false;
    }

    return true;
}

bool Shader::LoadFromFiles(
    const std::string& vertexPath,
    const std::string& fragmentPath,
    std::string& errorMessage) {
    Destroy();

    std::string vertSource;
    std::string fragSource;
    if (!ReadTextFile(vertexPath, vertSource, errorMessage) ||
        !ReadTextFile(fragmentPath, fragSource, errorMessage)) {
        return false;
    }

    GLuint vertShader = 0;
    GLuint fragShader = 0;
    if (!CompileStage(GL_VERTEX_SHADER, vertSource, vertexPath, vertShader, errorMessage)) {
        return false;
    }
    if (!CompileStage(GL_FRAGMENT_SHADER, fragSource, fragmentPath, fragShader, errorMessage)) {
        glDeleteShader(vertShader);
        return false;
    }

    const GLuint program = glCreateProgram();
    if (program == 0) {
        glDeleteShader(vertShader);
        glDeleteShader(fragShader);
        errorMessage = "glCreateProgram failed.";
        return false;
    }

    glAttachShader(program, vertShader);
    glAttachShader(program, fragShader);
    glLinkProgram(program);

    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        GLint logLen = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLen);
        std::string infoLog(static_cast<std::size_t>(logLen > 1 ? logLen : 1), '\0');
        if (logLen > 1) {
            glGetProgramInfoLog(program, logLen, nullptr, infoLog.data());
        }
        glDeleteProgram(program);
        errorMessage = "Shader program link error:\n" + infoLog;
        return false;
    }

    m_programId = program;
    return true;
}

void Shader::Bind() const {
    glUseProgram(m_programId);
}

void Shader::Unbind() {
    glUseProgram(0);
}

void Shader::Destroy() {
    if (m_programId != 0) {
        glDeleteProgram(m_programId);
        m_programId = 0;
    }
}

void Shader::SetMat4(const char* name, const glm::mat4& value) const {
    const GLint loc = glGetUniformLocation(m_programId, name);
    if (loc >= 0) {
        glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(value));
    }
}

void Shader::SetVec4(const char* name, const glm::vec4& value) const {
    const GLint loc = glGetUniformLocation(m_programId, name);
    if (loc >= 0) {
        glUniform4fv(loc, 1, glm::value_ptr(value));
    }
}

void Shader::SetInt(const char* name, int value) const {
    const GLint loc = glGetUniformLocation(m_programId, name);
    if (loc >= 0) {
        glUniform1i(loc, value);
    }
}

void Shader::SetFloat(const char* name, float value) const {
    const GLint loc = glGetUniformLocation(m_programId, name);
    if (loc >= 0) {
        glUniform1f(loc, value);
    }
}

}  // namespace spline_studio

