#include "Application.h"
#include "InputParser.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

void PrintUsage(const char* exeName) {
    std::cout << "Usage:\n"
              << "  " << exeName << " <points_file> <texture_file> <width> [options]\n"
              << "  " << exeName << " (launches with default sample assets)\n\n"
              << "Options:\n"
              << "  --mode <spline|wireframe|textured|combined>   Initial render mode\n"
              << "  --samples <int>                               Samples per spline segment (>= 1)\n"
              << "  --tiling <float>                              Texture repeat factor (> 0)\n"
              << "  --screenshot <path>                           Save PNG screenshot automatically\n"
              << "  --viewport-only                               Exclude UI panel from auto-screenshot\n"
              << "  --exit-after-screenshot                       Close cleanly after capturing screenshot\n"
              << "  --help, -h                                    Show this help message\n";
}

bool ParseStrictPositiveFloat(const std::string& text, float& outVal) {
    if (text.empty()) {
        return false;
    }
    char* endPtr = nullptr;
    const float val = std::strtof(text.c_str(), &endPtr);
    if (endPtr != text.c_str() + text.size() || !std::isfinite(val) || val <= 0.0f) {
        return false;
    }
    outVal = val;
    return true;
}

bool ParseStrictPositiveInt(const std::string& text, int& outVal) {
    if (text.empty()) {
        return false;
    }
    char* endPtr = nullptr;
    const long val = std::strtol(text.c_str(), &endPtr, 10);
    if (endPtr != text.c_str() + text.size() || val <= 0 || val > 10000) {
        return false;
    }
    outVal = static_cast<int>(val);
    return true;
}

bool ParseRenderMode(const std::string& modeStr, spline_studio::RenderMode& outMode) {
    if (modeStr == "spline") {
        outMode = spline_studio::RenderMode::Spline;
        return true;
    }
    if (modeStr == "wireframe") {
        outMode = spline_studio::RenderMode::Wireframe;
        return true;
    }
    if (modeStr == "textured") {
        outMode = spline_studio::RenderMode::Textured;
        return true;
    }
    if (modeStr == "combined") {
        outMode = spline_studio::RenderMode::Combined;
        return true;
    }
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    using namespace spline_studio;

    AppLaunchConfig config;
    config.pointsPath = "assets/sample_points.txt";
    config.texturePath = "assets/textures/asphalt.png";
    config.width = 0.5f;

    std::vector<std::string> positionalArgs;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            return 0;
        }
        if (arg == "--mode") {
            if (i + 1 >= argc || !ParseRenderMode(argv[++i], config.initialMode)) {
                std::cerr << "Error: --mode requires one of: spline, wireframe, textured, combined.\n";
                return 1;
            }
        } else if (arg == "--samples") {
            if (i + 1 >= argc || !ParseStrictPositiveInt(argv[++i], config.samplesPerSegment)) {
                std::cerr << "Error: --samples requires a positive integer.\n";
                return 1;
            }
        } else if (arg == "--tiling") {
            if (i + 1 >= argc || !ParseStrictPositiveFloat(argv[++i], config.textureTiling)) {
                std::cerr << "Error: --tiling requires a positive finite float.\n";
                return 1;
            }
        } else if (arg == "--screenshot") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --screenshot requires an output file path.\n";
                return 1;
            }
            config.autoScreenshotPath = argv[++i];
        } else if (arg == "--viewport-only") {
            config.includeUiInScreenshot = false;
        } else if (arg == "--exit-after-screenshot") {
            config.exitAfterScreenshot = true;
        } else if (arg.size() >= 2 && arg[0] == '-' &&
                   std::isdigit(static_cast<unsigned char>(arg[1])) == 0 && arg[1] != '.') {
            std::cerr << "Error: Unknown option '" << arg << "'.\n";
            PrintUsage(argv[0]);
            return 1;
        } else {
            positionalArgs.push_back(arg);
        }
    }

    if (!positionalArgs.empty()) {
        if (positionalArgs.size() != 3) {
            std::cerr << "Error: Expected either 0 positional arguments or exactly 3 positional arguments "
                         "(<points_file> <texture_file> <width>), got "
                      << positionalArgs.size() << ".\n";
            PrintUsage(argv[0]);
            return 1;
        }

        config.pointsPath = positionalArgs[0];
        config.texturePath = positionalArgs[1];
        if (!ParseStrictPositiveFloat(positionalArgs[2], config.width)) {
            std::cerr << "Error: Invalid geometry width '" << positionalArgs[2]
                      << "'. Width must be a positive finite number.\n";
            return 1;
        }
    }

    // Pre-validate input files before opening the OpenGL window.
    const std::string resolvedPoints = Application::ResolveResourcePath(config.pointsPath);
    const ParseResult precheck = InputParser::ParseFile(resolvedPoints);
    if (!precheck.success) {
        std::cerr << "Error: " << precheck.errorMessage << "\n";
        return 1;
    }

    const std::string resolvedTexture = Application::ResolveResourcePath(config.texturePath);
    if (!std::filesystem::exists(resolvedTexture)) {
        std::cerr << "Error: Texture file not found: " << config.texturePath << "\n";
        return 1;
    }

    Application app;
    std::string initError;
    if (!app.Initialize(config, initError)) {
        std::cerr << "Initialization Error: " << initError << "\n";
        return 1;
    }

    return app.Run();
}

