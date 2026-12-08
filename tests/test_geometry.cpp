#include "InputParser.h"
#include "Mesh.h"
#include "Spline.h"

#include <cmath>
#include <glm/geometric.hpp>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace spline_studio;

namespace {

int gTestsRun = 0;
int gTestsFailed = 0;

void ExpectTrue(bool cond, const std::string& expr, const char* file, int line) {
    ++gTestsRun;
    if (!cond) {
        ++gTestsFailed;
        std::cerr << "[FAIL] " << file << ":" << line << " Expected true: " << expr << "\n";
    }
}

void ExpectNear(float actual, float expected, float eps, const std::string& label, const char* file, int line) {
    ++gTestsRun;
    if (std::abs(actual - expected) > eps || !std::isfinite(actual)) {
        ++gTestsFailed;
        std::cerr << "[FAIL] " << file << ":" << line << " " << label
                  << " expected=" << expected << " actual=" << actual << "\n";
    }
}

#define EXPECT_TRUE(cond) ExpectTrue((cond), #cond, __FILE__, __LINE__)
#define EXPECT_NEAR(a, b, eps) ExpectNear((a), (b), (eps), #a " ~= " #b, __FILE__, __LINE__)

void TestInputParserValidAndEdgeCases() {
    const std::string text =
        "\n"
        "  0, 0  \r\n"
        "1.0,1.0\n"
        "1.0, 1.0\n"
        "\t2.5 , -3.25\n"
        "5,1\n"
        "7,8\n\n";

    const ParseResult res = InputParser::ParseString(text);
    EXPECT_TRUE(res.success);
    EXPECT_TRUE(res.rawPointCount == 6);
    EXPECT_TRUE(res.duplicatesRemoved == 1);
    EXPECT_TRUE(res.points.size() == 5);
    EXPECT_NEAR(res.points[2].x, 2.5f, 1e-5f);
    EXPECT_NEAR(res.points[2].y, -3.25f, 1e-5f);
}

void TestInputParserRejectsInvalidInputs() {
    EXPECT_TRUE(!InputParser::ParseString("").success);
    EXPECT_TRUE(!InputParser::ParseString("0,0\n").success);
    EXPECT_TRUE(!InputParser::ParseString("0,0\n0,0\n").success);
    EXPECT_TRUE(!InputParser::ParseString("0,0\n1,2,3\n").success);
    EXPECT_TRUE(!InputParser::ParseString("0,0\nabc,2\n").success);
    EXPECT_TRUE(!InputParser::ParseString("0,0\n1\n").success);
    EXPECT_TRUE(!InputParser::ParseString("0,0\nnan,1\n").success);
}

void TestCatmullRomPassesThroughControlPointsAndEndpoints() {
    const std::vector<glm::vec2> controlPts = {
        {0.0f, 0.0f},
        {1.0f, 1.0f},
        {2.0f, 3.0f},
        {5.0f, 1.0f},
        {7.0f, 8.0f}
    };

    const int samplesPerSeg = 16;
    CatmullRomSpline spline;
    std::string err;
    EXPECT_TRUE(spline.Build(controlPts, samplesPerSeg, err));

    const auto& samples = spline.Samples();
    // 4 segments * 16 samples + 1 final endpoint = 65 unique samples (no duplicates at boundaries).
    EXPECT_TRUE(samples.size() == (controlPts.size() - 1) * static_cast<std::size_t>(samplesPerSeg) + 1);

    // Every control point must appear at exact segment stride indices.
    for (std::size_t i = 0; i < controlPts.size(); ++i) {
        const std::size_t idx = i * static_cast<std::size_t>(samplesPerSeg);
        EXPECT_TRUE(samples[idx].isControlPoint);
        EXPECT_NEAR(samples[idx].position.x, controlPts[i].x, 1e-5f);
        EXPECT_NEAR(samples[idx].position.y, controlPts[i].y, 1e-5f);
    }

    // Arc length must start at 0 and increase monotonically.
    EXPECT_NEAR(samples.front().arcLength, 0.0f, 1e-6f);
    for (std::size_t i = 1; i < samples.size(); ++i) {
        EXPECT_TRUE(samples[i].arcLength > samples[i - 1].arcLength);
        EXPECT_NEAR(glm::length(samples[i].tangent), 1.0f, 1e-4f);
    }
    EXPECT_NEAR(spline.TotalLength(), samples.back().arcLength, 1e-5f);
    EXPECT_TRUE(spline.TotalLength() > 10.0f);
}

void TestTwoPointLinearCatmullRom() {
    const std::vector<glm::vec2> twoPts = {{1.0f, 2.0f}, {4.0f, 6.0f}};
    CatmullRomSpline spline;
    std::string err;
    EXPECT_TRUE(spline.Build(twoPts, 10, err));
    EXPECT_TRUE(spline.Samples().size() == 11);
    EXPECT_NEAR(spline.TotalLength(), 5.0f, 1e-4f);
    EXPECT_NEAR(spline.Samples()[5].position.x, 2.5f, 1e-4f);
    EXPECT_NEAR(spline.Samples()[5].position.y, 4.0f, 1e-4f);
}

void TestZeroLengthTangentSafety() {
    // Collinear reversal P0=(0,0), P1=(1,0), P2=(0,0) creates an instantaneous zero derivative
    // at an inflection/cusp; tangent normalization must remain unit length and finite.
    const std::vector<glm::vec2> pts = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}};
    CatmullRomSpline spline;
    std::string err;
    EXPECT_TRUE(spline.Build(pts, 8, err));
    for (const auto& s : spline.Samples()) {
        EXPECT_TRUE(std::isfinite(s.tangent.x) && std::isfinite(s.tangent.y));
        EXPECT_NEAR(glm::length(s.tangent), 1.0f, 1e-4f);
    }
}

void TestRibbonMeshCountsWidthAndUVs() {
    const std::vector<glm::vec2> controlPts = {
        {0.0f, 0.0f},
        {1.0f, 1.0f},
        {2.0f, 3.0f},
        {5.0f, 1.0f},
        {7.0f, 8.0f}
    };

    CatmullRomSpline spline;
    std::string err;
    EXPECT_TRUE(spline.Build(controlPts, 20, err));

    const float width = 0.5f;
    const float tiling = 1.5f;
    RibbonMesh mesh;
    EXPECT_TRUE(mesh.BuildFromSpline(spline, width, tiling, err));

    const std::size_t m = spline.Samples().size();
    EXPECT_TRUE(mesh.Vertices().size() == 2 * m);
    EXPECT_TRUE(mesh.Indices().size() == 6 * (m - 1));
    EXPECT_TRUE(mesh.Stats().vertexCount == 2 * m);
    EXPECT_TRUE(mesh.Stats().triangleCount == 2 * (m - 1));

    // Verify constant cross-sectional width, centerline symmetry, and UV generation.
    float prevU = -1.0f;
    for (std::size_t i = 0; i < m; ++i) {
        const MeshVertex& left = mesh.Vertices()[2 * i];
        const MeshVertex& right = mesh.Vertices()[2 * i + 1];

        const float crossWidth = glm::length(left.position - right.position);
        EXPECT_NEAR(crossWidth, width, 1e-4f);

        const glm::vec2 midpoint = 0.5f * (left.position + right.position);
        EXPECT_NEAR(midpoint.x, spline.Samples()[i].position.x, 1e-4f);
        EXPECT_NEAR(midpoint.y, spline.Samples()[i].position.y, 1e-4f);

        EXPECT_NEAR(left.uv.y, 1.0f, 1e-6f);
        EXPECT_NEAR(right.uv.y, 0.0f, 1e-6f);
        EXPECT_NEAR(left.uv.x, right.uv.x, 1e-6f);

        const float expectedU = (spline.Samples()[i].arcLength / width) * tiling;
        EXPECT_NEAR(left.uv.x, expectedU, 1e-4f);
        EXPECT_TRUE(left.uv.x > prevU);
        prevU = left.uv.x;
    }
}

void TestRibbonOverlapDetection() {
    // Tight U-turn with very wide ribbon must trigger overlap detection warning.
    const std::vector<glm::vec2> tightTurn = {
        {0.0f, 0.0f},
        {1.0f, 2.0f},
        {2.0f, 0.0f}
    };
    CatmullRomSpline spline;
    std::string err;
    EXPECT_TRUE(spline.Build(tightTurn, 16, err));

    RibbonMesh wideMesh;
    EXPECT_TRUE(wideMesh.BuildFromSpline(spline, 4.0f, 1.0f, err));
    EXPECT_TRUE(wideMesh.Stats().hasOverlapWarning);
    EXPECT_TRUE(wideMesh.Stats().overlapCount > 0);
}

void TestSamplePointsFileParse() {
#ifdef SPLINE_SOURCE_DIR
    const std::string path = std::string(SPLINE_SOURCE_DIR) + "/assets/sample_points.txt";
    const ParseResult res = InputParser::ParseFile(path);
    EXPECT_TRUE(res.success);
    EXPECT_TRUE(res.points.size() == 5);
#endif
}

}  // namespace

int main() {
    TestInputParserValidAndEdgeCases();
    TestInputParserRejectsInvalidInputs();
    TestCatmullRomPassesThroughControlPointsAndEndpoints();
    TestTwoPointLinearCatmullRom();
    TestZeroLengthTangentSafety();
    TestRibbonMeshCountsWidthAndUVs();
    TestRibbonOverlapDetection();
    TestSamplePointsFileParse();

    std::cout << "Ran " << gTestsRun << " assertions, " << gTestsFailed << " failed.\n";
    return gTestsFailed == 0 ? 0 : 1;
}

