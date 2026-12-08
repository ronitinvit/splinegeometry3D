#pragma once

#include "Camera.h"
#include "Mesh.h"
#include "Shader.h"
#include "Spline.h"
#include "Texture.h"

#include <glad/glad.h>
#include <glm/vec2.hpp>
#include <string>
#include <vector>

namespace spline_studio {

enum class RenderMode {
    Spline = 0,
    Wireframe = 1,
    Textured = 2,
    Combined = 3
};

struct RenderOptions {
    RenderMode mode = RenderMode::Combined;
    bool showControlPoints = true;
    bool showSplineCenterline = true;
    bool showGrid = true;
    bool showWireframeOverlay = true;
};

class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool Initialize(const std::string& shaderDir, std::string& errorMessage);
    void Shutdown();

    void UploadGeometry(const CatmullRomSpline& spline, const RibbonMesh& mesh);
    void Render(
        int viewportX,
        int viewportY,
        int viewportWidth,
        int viewportHeight,
        const Camera2D& camera,
        const Texture* texture,
        const RenderOptions& options);

private:
    void RenderGrid(const Camera2D& camera, const glm::mat4& viewProj);
    void DrawMeshFill(const glm::mat4& viewProj, const Texture* texture);
    void DrawMeshWireframe(const glm::mat4& viewProj, const glm::vec4& color);
    void DrawSplineAndControls(const glm::mat4& viewProj, const RenderOptions& options);

    Shader m_meshShader;
    Shader m_lineShader;

    GLuint m_meshVao = 0;
    GLuint m_meshVbo = 0;
    GLuint m_meshEbo = 0;
    GLsizei m_meshIndexCount = 0;

    GLuint m_splineVao = 0;
    GLuint m_splineVbo = 0;
    GLsizei m_splineVertexCount = 0;

    GLuint m_controlVao = 0;
    GLuint m_controlVbo = 0;
    GLsizei m_controlPointCount = 0;

    GLuint m_gridVao = 0;
    GLuint m_gridVbo = 0;
    std::vector<glm::vec2> m_gridMinorVerts;
    std::vector<glm::vec2> m_gridMajorVerts;
    std::vector<glm::vec2> m_gridAxisVerts;

    bool m_initialized = false;
};

}  // namespace spline_studio

