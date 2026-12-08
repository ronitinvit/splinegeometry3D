#pragma once

#include "Spline.h"

#include <cstdint>
#include <glm/vec2.hpp>
#include <string>
#include <vector>

namespace spline_studio {

struct MeshVertex {
    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 uv{0.0f, 0.0f};
};

struct MeshStats {
    std::size_t vertexCount = 0;
    std::size_t triangleCount = 0;
    std::size_t overlapCount = 0;
    std::size_t degenerateCount = 0;
    glm::vec2 boundsMin{0.0f, 0.0f};
    glm::vec2 boundsMax{0.0f, 0.0f};
    bool hasOverlapWarning = false;
    std::string warningMessage;
};

class RibbonMesh {
public:
    /// Generates an indexed flat ribbon mesh along the sampled spline.
    /// At each sample:
    ///   Normal      = (-tangent.y, tangent.x)
    ///   LeftVertex  = Position + Normal * (width / 2)
    ///   RightVertex = Position - Normal * (width / 2)
    bool BuildFromSpline(
        const CatmullRomSpline& spline,
        float width,
        float textureTiling,
        std::string& errorMessage);

    const std::vector<MeshVertex>& Vertices() const { return m_vertices; }
    const std::vector<std::uint32_t>& Indices() const { return m_indices; }
    const MeshStats& Stats() const { return m_stats; }
    float Width() const { return m_width; }
    float TextureTiling() const { return m_textureTiling; }
    bool IsValid() const { return !m_vertices.empty() && !m_indices.empty(); }

private:
    std::vector<MeshVertex> m_vertices;
    std::vector<std::uint32_t> m_indices;
    MeshStats m_stats;
    float m_width = 0.5f;
    float m_textureTiling = 1.0f;
};

}  // namespace spline_studio

