#include "Mesh.h"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>
#include <limits>

namespace spline_studio {

namespace {

constexpr float kAreaEpsilon = 1e-8f;

float SignedTriangleArea2(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c) {
    const glm::vec2 ab = b - a;
    const glm::vec2 ac = c - a;
    return ab.x * ac.y - ab.y * ac.x;
}

}  // namespace

bool RibbonMesh::BuildFromSpline(
    const CatmullRomSpline& spline,
    float width,
    float textureTiling,
    std::string& errorMessage) {
    m_vertices.clear();
    m_indices.clear();
    m_stats = MeshStats{};

    if (!spline.IsValid()) {
        errorMessage = "Cannot extrude ribbon mesh from an invalid or empty spline.";
        return false;
    }

    if (!std::isfinite(width) || width <= 0.0f) {
        errorMessage = "Geometry width must be a positive finite number.";
        return false;
    }

    if (!std::isfinite(textureTiling) || textureTiling <= 0.0f) {
        errorMessage = "Texture tiling must be a positive finite number.";
        return false;
    }

    m_width = width;
    m_textureTiling = textureTiling;

    const auto& samples = spline.Samples();
    const std::size_t sampleCount = samples.size();
    const float halfWidth = width * 0.5f;

    m_vertices.reserve(sampleCount * 2);
    m_indices.reserve((sampleCount - 1) * 6);

    glm::vec2 minPt(std::numeric_limits<float>::max());
    glm::vec2 maxPt(std::numeric_limits<float>::lowest());

    for (std::size_t i = 0; i < sampleCount; ++i) {
        const SplineSample& sample = samples[i];
        // Left-hand perpendicular unit normal to the unit tangent.
        const glm::vec2 normal(-sample.tangent.y, sample.tangent.x);

        const glm::vec2 leftPos = sample.position + normal * halfWidth;
        const glm::vec2 rightPos = sample.position - normal * halfWidth;

        // Normalize U by width so 1x1 UV maps to a WxW world square along the centerline.
        const float u = (sample.arcLength / width) * textureTiling;

        m_vertices.push_back(MeshVertex{leftPos, glm::vec2(u, 1.0f)});
        m_vertices.push_back(MeshVertex{rightPos, glm::vec2(u, 0.0f)});

        minPt = glm::min(minPt, glm::min(leftPos, rightPos));
        maxPt = glm::max(maxPt, glm::max(leftPos, rightPos));
    }

    for (std::size_t i = 0; i + 1 < sampleCount; ++i) {
        const std::uint32_t l0 = static_cast<std::uint32_t>(2 * i);
        const std::uint32_t r0 = static_cast<std::uint32_t>(2 * i + 1);
        const std::uint32_t l1 = static_cast<std::uint32_t>(2 * (i + 1));
        const std::uint32_t r1 = static_cast<std::uint32_t>(2 * (i + 1) + 1);

        // Consistent counter-clockwise winding: (R0, R1, L1) and (R0, L1, L0).
        m_indices.push_back(r0);
        m_indices.push_back(r1);
        m_indices.push_back(l1);

        m_indices.push_back(r0);
        m_indices.push_back(l1);
        m_indices.push_back(l0);

        const float area2A = SignedTriangleArea2(
            m_vertices[r0].position, m_vertices[r1].position, m_vertices[l1].position);
        const float area2B = SignedTriangleArea2(
            m_vertices[r0].position, m_vertices[l1].position, m_vertices[l0].position);

        if (std::abs(area2A) <= kAreaEpsilon) {
            ++m_stats.degenerateCount;
        } else if (area2A < 0.0f) {
            ++m_stats.overlapCount;
        }

        if (std::abs(area2B) <= kAreaEpsilon) {
            ++m_stats.degenerateCount;
        } else if (area2B < 0.0f) {
            ++m_stats.overlapCount;
        }
    }

    m_stats.vertexCount = m_vertices.size();
    m_stats.triangleCount = m_indices.size() / 3;
    m_stats.boundsMin = minPt;
    m_stats.boundsMax = maxPt;

    if (m_stats.overlapCount > 0) {
        m_stats.hasOverlapWarning = true;
        m_stats.warningMessage =
            "Local triangle inversion detected (" + std::to_string(m_stats.overlapCount) +
            " inverted triangle(s)): curvature radius is smaller than half-width.";
    } else if (m_stats.degenerateCount > 0) {
        m_stats.hasOverlapWarning = true;
        m_stats.warningMessage =
            "Detected " + std::to_string(m_stats.degenerateCount) +
            " near-degenerate triangle(s) along the ribbon.";
    }

    return true;
}

}  // namespace spline_studio

