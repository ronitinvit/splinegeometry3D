#include "Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace spline_studio {

namespace {

float ChooseGridStep(float worldHeight) {
    const float targetStep = std::max(worldHeight / 12.0f, 1e-3f);
    const float exponent = std::floor(std::log10(targetStep));
    const float base = std::pow(10.0f, exponent);
    const float normalized = targetStep / base;

    if (normalized < 1.5f) {
        return 1.0f * base;
    }
    if (normalized < 3.5f) {
        return 2.0f * base;
    }
    if (normalized < 7.5f) {
        return 5.0f * base;
    }
    return 10.0f * base;
}

}  // namespace

Renderer::~Renderer() {
    Shutdown();
}

bool Renderer::Initialize(const std::string& shaderDir, std::string& errorMessage) {
    Shutdown();

    const std::filesystem::path dir(shaderDir);
    if (!m_meshShader.LoadFromFiles(
            (dir / "vertex.glsl").string(),
            (dir / "fragment.glsl").string(),
            errorMessage)) {
        return false;
    }

    if (!m_lineShader.LoadFromFiles(
            (dir / "line_vertex.glsl").string(),
            (dir / "line_fragment.glsl").string(),
            errorMessage)) {
        m_meshShader.Destroy();
        return false;
    }

    // Mesh VAO/VBO/EBO
    glGenVertexArrays(1, &m_meshVao);
    glGenBuffers(1, &m_meshVbo);
    glGenBuffers(1, &m_meshEbo);
    glBindVertexArray(m_meshVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_meshVbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_meshEbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), reinterpret_cast<void*>(offsetof(MeshVertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), reinterpret_cast<void*>(offsetof(MeshVertex, uv)));

    // Spline centerline VAO/VBO
    glGenVertexArrays(1, &m_splineVao);
    glGenBuffers(1, &m_splineVbo);
    glBindVertexArray(m_splineVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_splineVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);

    // Control points VAO/VBO
    glGenVertexArrays(1, &m_controlVao);
    glGenBuffers(1, &m_controlVbo);
    glBindVertexArray(m_controlVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_controlVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);

    // Dynamic grid VAO/VBO
    glGenVertexArrays(1, &m_gridVao);
    glGenBuffers(1, &m_gridVbo);
    glBindVertexArray(m_gridVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_gridVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    m_initialized = true;
    return true;
}

void Renderer::Shutdown() {
    auto deleteBuffer = [](GLuint& buf) {
        if (buf != 0) {
            glDeleteBuffers(1, &buf);
            buf = 0;
        }
    };
    auto deleteVao = [](GLuint& vao) {
        if (vao != 0) {
            glDeleteVertexArrays(1, &vao);
            vao = 0;
        }
    };

    deleteBuffer(m_meshVbo);
    deleteBuffer(m_meshEbo);
    deleteVao(m_meshVao);
    m_meshIndexCount = 0;

    deleteBuffer(m_splineVbo);
    deleteVao(m_splineVao);
    m_splineVertexCount = 0;

    deleteBuffer(m_controlVbo);
    deleteVao(m_controlVao);
    m_controlPointCount = 0;

    deleteBuffer(m_gridVbo);
    deleteVao(m_gridVao);

    m_meshShader.Destroy();
    m_lineShader.Destroy();
    m_initialized = false;
}

void Renderer::UploadGeometry(const CatmullRomSpline& spline, const RibbonMesh& mesh) {
    if (!m_initialized) {
        return;
    }

    // Upload extruded ribbon vertices and triangle indices.
    const auto& vertices = mesh.Vertices();
    const auto& indices = mesh.Indices();
    glBindVertexArray(m_meshVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_meshVbo);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(MeshVertex)),
        vertices.empty() ? nullptr : vertices.data(),
        GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_meshEbo);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)),
        indices.empty() ? nullptr : indices.data(),
        GL_DYNAMIC_DRAW);
    m_meshIndexCount = static_cast<GLsizei>(indices.size());

    // Upload spline centerline polyline vertices.
    std::vector<glm::vec2> splinePositions;
    splinePositions.reserve(spline.Samples().size());
    for (const auto& s : spline.Samples()) {
        splinePositions.push_back(s.position);
    }
    glBindVertexArray(m_splineVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_splineVbo);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(splinePositions.size() * sizeof(glm::vec2)),
        splinePositions.empty() ? nullptr : splinePositions.data(),
        GL_DYNAMIC_DRAW);
    m_splineVertexCount = static_cast<GLsizei>(splinePositions.size());

    // Upload original control points.
    const auto& controlPts = spline.ControlPoints();
    glBindVertexArray(m_controlVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_controlVbo);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(controlPts.size() * sizeof(glm::vec2)),
        controlPts.empty() ? nullptr : controlPts.data(),
        GL_DYNAMIC_DRAW);
    m_controlPointCount = static_cast<GLsizei>(controlPts.size());

    glBindVertexArray(0);
}

void Renderer::Render(
    int viewportX,
    int viewportY,
    int viewportWidth,
    int viewportHeight,
    const Camera2D& camera,
    const Texture* texture,
    const RenderOptions& options) {
    if (!m_initialized || viewportWidth <= 0 || viewportHeight <= 0) {
        return;
    }

    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);
    glEnable(GL_SCISSOR_TEST);
    glScissor(viewportX, viewportY, viewportWidth, viewportHeight);

    // Charcoal viewport background.
    glClearColor(0.165f, 0.175f, 0.195f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_PROGRAM_POINT_SIZE);

    const glm::mat4 viewProj = camera.GetViewProjectionMatrix();

    if (options.showGrid) {
        RenderGrid(camera, viewProj);
    }

    switch (options.mode) {
        case RenderMode::Spline:
            DrawSplineAndControls(viewProj, options);
            break;

        case RenderMode::Wireframe:
            DrawMeshWireframe(viewProj, glm::vec4(0.47f, 0.57f, 0.94f, 0.95f));
            DrawSplineAndControls(viewProj, options);
            break;

        case RenderMode::Textured:
            DrawMeshFill(viewProj, texture);
            DrawSplineAndControls(viewProj, options);
            break;

        case RenderMode::Combined:
            DrawMeshFill(viewProj, texture);
            if (options.showWireframeOverlay) {
                DrawMeshWireframe(viewProj, glm::vec4(0.44f, 0.65f, 0.98f, 0.78f));
            }
            DrawSplineAndControls(viewProj, options);
            break;
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_SCISSOR_TEST);
    Shader::Unbind();
}

void Renderer::RenderGrid(const Camera2D& camera, const glm::mat4& viewProj) {
    glm::vec2 minPt(0.0f);
    glm::vec2 maxPt(0.0f);
    camera.GetVisibleBounds(minPt, maxPt);

    const float step = ChooseGridStep(2.0f * camera.HalfHeight());
    const float majorStep = step * 5.0f;

    m_gridMinorVerts.clear();
    m_gridMajorVerts.clear();
    m_gridAxisVerts.clear();

    const int startX = static_cast<int>(std::floor(minPt.x / step));
    const int endX = static_cast<int>(std::ceil(maxPt.x / step));
    const int startY = static_cast<int>(std::floor(minPt.y / step));
    const int endY = static_cast<int>(std::ceil(maxPt.y / step));

    // Cap line count on extreme zoom values to guarantee smooth frame times.
    if ((endX - startX) > 250 || (endY - startY) > 250) {
        return;
    }

    for (int ix = startX; ix <= endX; ++ix) {
        const float x = static_cast<float>(ix) * step;
        if (ix == 0) {
            m_gridAxisVerts.emplace_back(0.0f, minPt.y);
            m_gridAxisVerts.emplace_back(0.0f, maxPt.y);
        } else if (std::abs(std::fmod(x, majorStep)) < step * 0.1f) {
            m_gridMajorVerts.emplace_back(x, minPt.y);
            m_gridMajorVerts.emplace_back(x, maxPt.y);
        } else {
            m_gridMinorVerts.emplace_back(x, minPt.y);
            m_gridMinorVerts.emplace_back(x, maxPt.y);
        }
    }

    for (int iy = startY; iy <= endY; ++iy) {
        const float y = static_cast<float>(iy) * step;
        if (iy == 0) {
            m_gridAxisVerts.emplace_back(minPt.x, 0.0f);
            m_gridAxisVerts.emplace_back(maxPt.x, 0.0f);
        } else if (std::abs(std::fmod(y, majorStep)) < step * 0.1f) {
            m_gridMajorVerts.emplace_back(minPt.x, y);
            m_gridMajorVerts.emplace_back(maxPt.x, y);
        } else {
            m_gridMinorVerts.emplace_back(minPt.x, y);
            m_gridMinorVerts.emplace_back(maxPt.x, y);
        }
    }

    m_lineShader.Bind();
    m_lineShader.SetMat4("uViewProjection", viewProj);
    m_lineShader.SetFloat("uPointSize", 1.0f);
    glBindVertexArray(m_gridVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_gridVbo);
    glLineWidth(1.0f);

    auto drawBatch = [&](const std::vector<glm::vec2>& verts, const glm::vec4& color) {
        if (verts.empty()) {
            return;
        }
        m_lineShader.SetVec4("uColor", color);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(verts.size() * sizeof(glm::vec2)),
            verts.data(),
            GL_STREAM_DRAW);
        glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(verts.size()));
    };

    drawBatch(m_gridMinorVerts, glm::vec4(1.0f, 1.0f, 1.0f, 0.05f));
    drawBatch(m_gridMajorVerts, glm::vec4(1.0f, 1.0f, 1.0f, 0.11f));
    drawBatch(m_gridAxisVerts, glm::vec4(0.32f, 0.58f, 0.90f, 0.35f));

    glBindVertexArray(0);
}

void Renderer::DrawMeshFill(const glm::mat4& viewProj, const Texture* texture) {
    if (m_meshIndexCount <= 0) {
        return;
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    m_meshShader.Bind();
    m_meshShader.SetMat4("uViewProjection", viewProj);

    if (texture != nullptr && texture->IsValid()) {
        texture->Bind(0);
        m_meshShader.SetInt("uTexture", 0);
        m_meshShader.SetInt("uUseTexture", 1);
        m_meshShader.SetVec4("uColor", glm::vec4(1.0f));
    } else {
        m_meshShader.SetInt("uUseTexture", 0);
        m_meshShader.SetVec4("uColor", glm::vec4(0.28f, 0.44f, 0.68f, 0.85f));
    }

    glBindVertexArray(m_meshVao);
    glDrawElements(GL_TRIANGLES, m_meshIndexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    Texture::Unbind(0);
}

void Renderer::DrawMeshWireframe(const glm::mat4& viewProj, const glm::vec4& color) {
    if (m_meshIndexCount <= 0) {
        return;
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glLineWidth(1.25f);
    m_meshShader.Bind();
    m_meshShader.SetMat4("uViewProjection", viewProj);
    m_meshShader.SetInt("uUseTexture", 0);
    m_meshShader.SetVec4("uColor", color);

    glBindVertexArray(m_meshVao);
    glDrawElements(GL_TRIANGLES, m_meshIndexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void Renderer::DrawSplineAndControls(const glm::mat4& viewProj, const RenderOptions& options) {
    m_lineShader.Bind();
    m_lineShader.SetMat4("uViewProjection", viewProj);

    if (options.showSplineCenterline && m_splineVertexCount > 1) {
        glLineWidth(1.75f);
        m_lineShader.SetFloat("uPointSize", 1.0f);
        m_lineShader.SetVec4("uColor", glm::vec4(0.95f, 0.96f, 0.98f, 0.95f));
        glBindVertexArray(m_splineVao);
        glDrawArrays(GL_LINE_STRIP, 0, m_splineVertexCount);
    }

    if (options.showControlPoints && m_controlPointCount > 0) {
        glBindVertexArray(m_controlVao);

        // Dark outer halo for visual contrast against bright textures.
        m_lineShader.SetFloat("uPointSize", 10.0f);
        m_lineShader.SetVec4("uColor", glm::vec4(0.08f, 0.09f, 0.11f, 0.95f));
        glDrawArrays(GL_POINTS, 0, m_controlPointCount);

        // Highlight starting control point in yellow.
        m_lineShader.SetFloat("uPointSize", 7.0f);
        m_lineShader.SetVec4("uColor", glm::vec4(0.98f, 0.84f, 0.22f, 1.0f));
        glDrawArrays(GL_POINTS, 0, 1);

        // Remaining control points (crisp white).
        if (m_controlPointCount > 1) {
            m_lineShader.SetVec4("uColor", glm::vec4(0.98f, 0.98f, 1.0f, 1.0f));
            glDrawArrays(GL_POINTS, 1, m_controlPointCount - 1);
        }
    }

    glBindVertexArray(0);
}

}  // namespace spline_studio

