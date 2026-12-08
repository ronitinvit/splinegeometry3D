#pragma once

#include <glm/vec2.hpp>
#include <string>
#include <vector>

namespace spline_studio {

struct ParseResult {
    bool success = false;
    std::vector<glm::vec2> points;
    std::string errorMessage;
    std::string warningMessage;
    std::size_t rawPointCount = 0;
    std::size_t duplicatesRemoved = 0;
};

class InputParser {
public:
    /// Parses 2D comma-separated floating-point control points from a file.
    /// Trims whitespace, skips empty lines, validates syntax/finiteness,
    /// collapses consecutive duplicate points within epsilon, and requires
    /// at least 2 distinct control points.
    static ParseResult ParseFile(const std::string& filePath, float duplicateEpsilon = 1e-6f);

    /// Parses 2D comma-separated control points from an in-memory text buffer.
    static ParseResult ParseString(const std::string& content, float duplicateEpsilon = 1e-6f);
};

}  // namespace spline_studio

