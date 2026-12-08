#include "InputParser.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <glm/geometric.hpp>
#include <sstream>

namespace spline_studio {

namespace {

std::string Trim(const std::string& text) {
    const auto first = std::find_if_not(text.begin(), text.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
    if (first == text.end()) {
        return {};
    }
    const auto last = std::find_if_not(text.rbegin(), text.rend(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    }).base();
    return std::string(first, last);
}

bool ParseStrictFloat(const std::string& token, float& outValue) {
    const std::string trimmed = Trim(token);
    if (trimmed.empty()) {
        return false;
    }

    char* endPtr = nullptr;
    const float value = std::strtof(trimmed.c_str(), &endPtr);
    if (endPtr != trimmed.c_str() + trimmed.size()) {
        return false;
    }
    if (!std::isfinite(value)) {
        return false;
    }

    outValue = value;
    return true;
}

}  // namespace

ParseResult InputParser::ParseFile(const std::string& filePath, float duplicateEpsilon) {
    ParseResult result;
    if (filePath.empty()) {
        result.errorMessage = "Input point file path is empty.";
        return result;
    }

    std::ifstream file(filePath);
    if (!file.is_open()) {
        result.errorMessage = "Failed to open control point file: " + filePath;
        return result;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad()) {
        result.errorMessage = "Failed while reading control point file: " + filePath;
        return result;
    }

    return ParseString(buffer.str(), duplicateEpsilon);
}

ParseResult InputParser::ParseString(const std::string& content, float duplicateEpsilon) {
    ParseResult result;
    std::istringstream stream(content);
    std::string line;
    std::size_t lineNumber = 0;

    std::vector<glm::vec2> rawPoints;

    while (std::getline(stream, line)) {
        ++lineNumber;
        // Handle optional UTF-8 BOM on the first line.
        if (lineNumber == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }

        const std::string trimmed = Trim(line);
        if (trimmed.empty()) {
            continue;
        }

        const std::size_t firstComma = trimmed.find(',');
        if (firstComma == std::string::npos) {
            result.errorMessage =
                "Malformed coordinate on line " + std::to_string(lineNumber) +
                ": expected 'x,y' but found '" + trimmed + "'.";
            return result;
        }

        if (trimmed.find(',', firstComma + 1) != std::string::npos) {
            result.errorMessage =
                "Malformed coordinate on line " + std::to_string(lineNumber) +
                ": expected exactly two comma-separated values, found '" + trimmed + "'.";
            return result;
        }

        const std::string xToken = trimmed.substr(0, firstComma);
        const std::string yToken = trimmed.substr(firstComma + 1);

        float x = 0.0f;
        float y = 0.0f;
        if (!ParseStrictFloat(xToken, x) || !ParseStrictFloat(yToken, y)) {
            result.errorMessage =
                "Invalid numeric coordinate on line " + std::to_string(lineNumber) +
                ": '" + trimmed + "'.";
            return result;
        }

        rawPoints.emplace_back(x, y);
    }

    result.rawPointCount = rawPoints.size();

    if (rawPoints.empty()) {
        result.errorMessage = "Control point file contains no valid coordinates.";
        return result;
    }

    // Collapse consecutive duplicate points to prevent zero-length Catmull-Rom segments.
    const float epsSq = duplicateEpsilon * duplicateEpsilon;
    result.points.reserve(rawPoints.size());
    for (const glm::vec2& pt : rawPoints) {
        if (result.points.empty()) {
            result.points.push_back(pt);
        } else {
            const glm::vec2 diff = pt - result.points.back();
            if (glm::dot(diff, diff) <= epsSq) {
                ++result.duplicatesRemoved;
            } else {
                result.points.push_back(pt);
            }
        }
    }

    if (result.duplicatesRemoved > 0) {
        result.warningMessage =
            "Removed " + std::to_string(result.duplicatesRemoved) +
            " consecutive duplicate control point(s).";
    }

    if (result.points.size() < 2) {
        result.errorMessage =
            "At least 2 distinct control points are required to construct a spline (found " +
            std::to_string(result.points.size()) + ").";
        result.points.clear();
        return result;
    }

    result.success = true;
    return result;
}

}  // namespace spline_studio

