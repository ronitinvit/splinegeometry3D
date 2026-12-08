#pragma once

#include <glm/vec2.hpp>
#include <string>
#include <vector>

namespace spline_studio {

struct SplineSample {
    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 tangent{1.0f, 0.0f};  ///< Unit tangent vector at this sample.
    float arcLength = 0.0f;         ///< Cumulative arc length from start of spline.
    bool isControlPoint = false;    ///< True when sample lies directly on a control point.
};

class CatmullRomSpline {
public:
    /// Evaluates a single uniform Catmull-Rom segment between P1 (t=0) and P2 (t=1):
    /// C(t) = 0.5 * [ 2*P1 + (-P0 + P2)*t + (2*P0 - 5*P1 + 4*P2 - P3)*t^2
    ///              + (-P0 + 3*P1 - 3*P2 + P3)*t^3 ]
    static glm::vec2 EvaluatePosition(
        const glm::vec2& p0,
        const glm::vec2& p1,
        const glm::vec2& p2,
        const glm::vec2& p3,
        float t);

    /// Evaluates the exact analytical derivative C'(t) of the uniform Catmull-Rom segment.
    static glm::vec2 EvaluateDerivative(
        const glm::vec2& p0,
        const glm::vec2& p1,
        const glm::vec2& p2,
        const glm::vec2& p3,
        float t);

    /// Builds sampled points, normalized tangents, and cumulative arc length
    /// from an ordered list of >= 2 distinct control points.
    /// Returns false and sets errorMessage if inputs are invalid.
    bool Build(
        const std::vector<glm::vec2>& controlPoints,
        int samplesPerSegment,
        std::string& errorMessage);

    const std::vector<glm::vec2>& ControlPoints() const { return m_controlPoints; }
    const std::vector<SplineSample>& Samples() const { return m_samples; }
    float TotalLength() const { return m_totalLength; }
    int SamplesPerSegment() const { return m_samplesPerSegment; }
    bool IsValid() const { return m_samples.size() >= 2; }

private:
    std::vector<glm::vec2> m_controlPoints;
    std::vector<SplineSample> m_samples;
    float m_totalLength = 0.0f;
    int m_samplesPerSegment = 16;
};

}  // namespace spline_studio

