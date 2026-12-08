#include "Camera.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace spline_studio {

namespace {
constexpr float kMinHalfHeight = 0.05f;
constexpr float kMaxHalfHeight = 5000.0f;
}  // namespace

void Camera2D::SetAspectRatio(float aspectRatio) {
    if (std::isfinite(aspectRatio) && aspectRatio > 0.01f) {
        m_aspectRatio = aspectRatio;
    }
}

void Camera2D::FitBounds(const glm::vec2& minPt, const glm::vec2& maxPt, float paddingRatio) {
    const glm::vec2 size = maxPt - minPt;
    const float safeWidth = std::max(size.x, 0.5f);
    const float safeHeight = std::max(size.y, 0.5f);

    const float paddedHalfH = 0.5f * safeHeight * (1.0f + paddingRatio);
    const float paddedHalfW = 0.5f * safeWidth * (1.0f + paddingRatio);
    const float requiredHalfHForWidth = paddedHalfW / std::max(m_aspectRatio, 0.01f);

    m_fittedCenter = 0.5f * (minPt + maxPt);
    m_fittedHalfHeight = std::clamp(
        std::max(paddedHalfH, requiredHalfHForWidth),
        kMinHalfHeight,
        kMaxHalfHeight);

    ResetToFitted();
}

void Camera2D::ResetToFitted() {
    m_center = m_fittedCenter;
    m_halfHeight = m_fittedHalfHeight;
}

void Camera2D::ZoomAtNdc(float zoomFactor, const glm::vec2& ndc) {
    if (!std::isfinite(zoomFactor) || zoomFactor <= 0.0f) {
        return;
    }

    const float oldHalfW = m_halfHeight * m_aspectRatio;
    const float oldHalfH = m_halfHeight;
    const glm::vec2 worldBefore(
        m_center.x + ndc.x * oldHalfW,
        m_center.y + ndc.y * oldHalfH);

    m_halfHeight = std::clamp(m_halfHeight * zoomFactor, kMinHalfHeight, kMaxHalfHeight);

    const float newHalfW = m_halfHeight * m_aspectRatio;
    const float newHalfH = m_halfHeight;
    m_center.x = worldBefore.x - ndc.x * newHalfW;
    m_center.y = worldBefore.y - ndc.y * newHalfH;
}

void Camera2D::PanPixels(float deltaX, float deltaY, float viewportWidth, float viewportHeight) {
    if (viewportWidth <= 1.0f || viewportHeight <= 1.0f) {
        return;
    }

    const float worldHeight = 2.0f * m_halfHeight;
    const float worldWidth = worldHeight * m_aspectRatio;

    m_center.x -= (deltaX / viewportWidth) * worldWidth;
    m_center.y += (deltaY / viewportHeight) * worldHeight;
}

glm::mat4 Camera2D::GetViewProjectionMatrix() const {
    const float halfWidth = m_halfHeight * m_aspectRatio;
    return glm::ortho(
        m_center.x - halfWidth,
        m_center.x + halfWidth,
        m_center.y - m_halfHeight,
        m_center.y + m_halfHeight,
        -1.0f,
        1.0f);
}

void Camera2D::GetVisibleBounds(glm::vec2& outMin, glm::vec2& outMax) const {
    const float halfWidth = m_halfHeight * m_aspectRatio;
    outMin = glm::vec2(m_center.x - halfWidth, m_center.y - m_halfHeight);
    outMax = glm::vec2(m_center.x + halfWidth, m_center.y + m_halfHeight);
}

}  // namespace spline_studio

