#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>

namespace spline_studio {

class Camera2D {
public:
    void SetAspectRatio(float aspectRatio);
    void FitBounds(const glm::vec2& minPt, const glm::vec2& maxPt, float paddingRatio = 0.16f);
    void ResetToFitted();

    /// Zooms smoothly toward a normalized device coordinate in [-1, 1] within the viewport.
    void ZoomAtNdc(float zoomFactor, const glm::vec2& ndc);

    /// Pans the camera using pixel delta in the current viewport.
    void PanPixels(float deltaX, float deltaY, float viewportWidth, float viewportHeight);

    glm::mat4 GetViewProjectionMatrix() const;
    void GetVisibleBounds(glm::vec2& outMin, glm::vec2& outMax) const;

    const glm::vec2& Center() const { return m_center; }
    float HalfHeight() const { return m_halfHeight; }
    float AspectRatio() const { return m_aspectRatio; }

private:
    glm::vec2 m_center{3.5f, 4.0f};
    float m_halfHeight = 5.5f;
    float m_aspectRatio = 16.0f / 9.0f;

    glm::vec2 m_fittedCenter{3.5f, 4.0f};
    float m_fittedHalfHeight = 5.5f;
};

}  // namespace spline_studio

