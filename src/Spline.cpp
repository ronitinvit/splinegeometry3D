#include "Spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <glm/geometric.hpp>

namespace spline_studio {

namespace {

constexpr float kTangentEpsilon = 1e-7f;

glm::vec2 SafeNormalizeTangent(
    const glm::vec2& rawDerivative,
    const glm::vec2& chordFallback,
    const glm::vec2& previousTangent) {
    const float derivLen = glm::length(rawDerivative);
    if (derivLen > kTangentEpsilon && std::isfinite(derivLen)) {
        return rawDerivative / derivLen;
    }

    const float chordLen = glm::length(chordFallback);
    if (chordLen > kTangentEpsilon && std::isfinite(chordLen)) {
        return chordFallback / chordLen;
    }

    const float prevLen = glm::length(previousTangent);
    if (prevLen > kTangentEpsilon && std::isfinite(prevLen)) {
        return previousTangent / prevLen;
    }

    return glm::vec2(1.0f, 0.0f);
}

}  // namespace

glm::vec2 CatmullRomSpline::EvaluatePosition(
    const glm::vec2& p0,
    const glm::vec2& p1,
    const glm::vec2& p2,
    const glm::vec2& p3,
    float t) {
    const float t2 = t * t;
    const float t3 = t2 * t;

    const glm::vec2 a = 2.0f * p1;
    const glm::vec2 b = -p0 + p2;
    const glm::vec2 c = 2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3;
    const glm::vec2 d = -p0 + 3.0f * p1 - 3.0f * p2 + p3;

    return 0.5f * (a + b * t + c * t2 + d * t3);
}

glm::vec2 CatmullRomSpline::EvaluateDerivative(
    const glm::vec2& p0,
    const glm::vec2& p1,
    const glm::vec2& p2,
    const glm::vec2& p3,
    float t) {
    const float t2 = t * t;

    const glm::vec2 b = -p0 + p2;
    const glm::vec2 c = 2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3;
    const glm::vec2 d = -p0 + 3.0f * p1 - 3.0f * p2 + p3;

    return 0.5f * (b + 2.0f * c * t + 3.0f * d * t2);
}

bool CatmullRomSpline::Build(
    const std::vector<glm::vec2>& controlPoints,
    int samplesPerSegment,
    std::string& errorMessage) {
    m_controlPoints.clear();
    m_samples.clear();
    m_totalLength = 0.0f;

    if (controlPoints.size() < 2) {
        errorMessage = "Catmull-Rom spline requires at least 2 control points.";
        return false;
    }

    if (samplesPerSegment < 1) {
        errorMessage = "Samples per segment must be at least 1.";
        return false;
    }

    for (std::size_t i = 0; i < controlPoints.size(); ++i) {
        if (!std::isfinite(controlPoints[i].x) || !std::isfinite(controlPoints[i].y)) {
            errorMessage = "Control point " + std::to_string(i) + " contains non-finite coordinates.";
            return false;
        }
    }

    m_controlPoints = controlPoints;
    m_samplesPerSegment = samplesPerSegment;

    const std::size_t n = controlPoints.size();
    const std::size_t segmentCount = n - 1;
    m_samples.reserve(segmentCount * static_cast<std::size_t>(samplesPerSegment) + 1);

    // Linear reflection synthesizes phantom endpoints P_-1 and P_n so the curve
    // starts at P_0 and ends at P_{n-1} with smooth, well-defined endpoint tangents.
    auto getPoint = [&](std::ptrdiff_t idx) -> glm::vec2 {
        if (idx < 0) {
            return 2.0f * controlPoints[0] - controlPoints[1];
        }
        if (idx >= static_cast<std::ptrdiff_t>(n)) {
            return 2.0f * controlPoints[n - 1] - controlPoints[n - 2];
        }
        return controlPoints[static_cast<std::size_t>(idx)];
    };

    glm::vec2 previousTangent(1.0f, 0.0f);

    for (std::size_t seg = 0; seg < segmentCount; ++seg) {
        const glm::vec2 p0 = getPoint(static_cast<std::ptrdiff_t>(seg) - 1);
        const glm::vec2 p1 = getPoint(static_cast<std::ptrdiff_t>(seg));
        const glm::vec2 p2 = getPoint(static_cast<std::ptrdiff_t>(seg) + 1);
        const glm::vec2 p3 = getPoint(static_cast<std::ptrdiff_t>(seg) + 2);
        const glm::vec2 chord = p2 - p1;

        // Sample t in [0, 1) for every segment to avoid duplicate boundary points,
        // and append t = 1 on the final segment to reach the last control point exactly.
        const int stepLimit = (seg + 1 == segmentCount) ? samplesPerSegment : (samplesPerSegment - 1);

        for (int step = 0; step <= stepLimit; ++step) {
            const float t = static_cast<float>(step) / static_cast<float>(samplesPerSegment);

            SplineSample sample;
            if (step == 0) {
                sample.position = p1;
                sample.isControlPoint = true;
            } else if (step == samplesPerSegment) {
                sample.position = p2;
                sample.isControlPoint = true;
            } else {
                sample.position = EvaluatePosition(p0, p1, p2, p3, t);
                sample.isControlPoint = false;
            }

            const glm::vec2 deriv = EvaluateDerivative(p0, p1, p2, p3, t);
            sample.tangent = SafeNormalizeTangent(deriv, chord, previousTangent);
            previousTangent = sample.tangent;

            if (m_samples.empty()) {
                sample.arcLength = 0.0f;
            } else {
                const float ds = glm::length(sample.position - m_samples.back().position);
                m_totalLength += ds;
                sample.arcLength = m_totalLength;
            }

            m_samples.push_back(sample);
        }
    }

    return true;
}

}  // namespace spline_studio

