#pragma once

#include "Camera.h"
#include "Mesh.h"
#include "Renderer.h"
#include "Spline.h"
#include "Texture.h"

#include <string>
#include <vector>

struct GLFWwindow;

namespace spline_studio {

struct AppLaunchConfig {
    std::string pointsPath;
    std::string texturePath;
    float width = 0.5f;
    int samplesPerSegment = 24;
    float textureTiling = 1.0f;
    RenderMode initialMode = RenderMode::Combined;
    std::string autoScreenshotPath;
    bool exitAfterScreenshot = false;
    bool includeUiInScreenshot = true;
};

class Application {
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool Initialize(const AppLaunchConfig& config, std::string& errorMessage);
    int Run();
    void Shutdown();

    /// Resolves a relative asset/shader path against CWD or compiled source directory.
    static std::string ResolveResourcePath(const std::string& relativeOrAbsolutePath);

private:
    bool ReloadControlPoints(const std::string& path, bool refitCamera);
    bool ReloadTexture(const std::string& path);
    bool RebuildGeometry(bool refitCamera);

    void RenderUi(int windowWidth, int windowHeight);
    bool SaveScreenshotPng(const std::string& outputPath, bool includeUi, std::string& outMessage);
    std::string GenerateDefaultScreenshotPath() const;

    void HandleMouseScroll(double yOffset);
    void UpdateMousePan(double cursorX, double cursorY, bool mouseDownInViewport);

    static void ScrollCallback(GLFWwindow* window, double xOffset, double yOffset);
    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);

    GLFWwindow* m_window = nullptr;
    Renderer m_renderer;
    Camera2D m_camera;

    std::vector<glm::vec2> m_controlPoints;
    CatmullRomSpline m_spline;
    RibbonMesh m_mesh;
    Texture m_texture;
    RenderOptions m_renderOptions;

    std::string m_pointsPath;
    std::string m_texturePath;
    char m_pointsPathBuf[512]{};
    char m_texturePathBuf[512]{};

    float m_width = 0.5f;
    int m_samplesPerSegment = 24;
    float m_textureTiling = 1.0f;

    std::string m_statusMessage;
    bool m_statusIsError = false;
    std::string m_screenshotStatus;
    bool m_screenshotStatusIsError = false;

    std::string m_autoScreenshotPath;
    std::string m_pendingManualScreenshotPath;
    bool m_exitAfterScreenshot = false;
    bool m_includeUiInScreenshot = true;
    int m_renderedFrameCount = 0;
    int m_exitCode = 0;

    float m_sidebarWidthCss = 340.0f;
    int m_viewportX = 0;
    int m_viewportY = 0;
    int m_viewportW = 1;
    int m_viewportH = 1;
    float m_dpiScaleX = 1.0f;
    float m_dpiScaleY = 1.0f;

    bool m_isPanning = false;
    double m_lastMouseX = 0.0;
    double m_lastMouseY = 0.0;

    double m_fpsTimer = 0.0;
    int m_fpsFrames = 0;
    float m_currentFps = 0.0f;

    bool m_imguiInitialized = false;
};

}  // namespace spline_studio

