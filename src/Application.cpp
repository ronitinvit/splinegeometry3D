#include "Application.h"
#include "InputParser.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <stb_image_write.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#endif

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace spline_studio {

namespace {

void CopyPathToBuffer(const std::string& path, char* buffer, std::size_t bufferSize) {
    if (bufferSize == 0) {
        return;
    }
    std::strncpy(buffer, path.c_str(), bufferSize - 1);
    buffer[bufferSize - 1] = '\0';
}

void ApplyStudioTheme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding = 0.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 5.0f;
    style.GrabRounding = 4.0f;
    style.ScrollbarRounding = 6.0f;
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(8.0f, 5.0f);
    style.FramePadding = ImVec2(7.0f, 4.0f);
    style.WindowPadding = ImVec2(12.0f, 10.0f);

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.12f, 0.14f, 1.00f);
    c[ImGuiCol_ChildBg] = ImVec4(0.135f, 0.145f, 0.17f, 1.00f);
    c[ImGuiCol_Border] = ImVec4(0.22f, 0.25f, 0.30f, 0.90f);
    c[ImGuiCol_FrameBg] = ImVec4(0.17f, 0.19f, 0.22f, 1.00f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.21f, 0.24f, 0.29f, 1.00f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.24f, 0.29f, 0.36f, 1.00f);
    c[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.11f, 0.13f, 1.00f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.14f, 0.17f, 1.00f);
    c[ImGuiCol_Button] = ImVec4(0.20f, 0.34f, 0.54f, 0.85f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.27f, 0.46f, 0.72f, 1.00f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.22f, 0.40f, 0.66f, 1.00f);
    c[ImGuiCol_Header] = ImVec4(0.20f, 0.34f, 0.54f, 0.65f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.44f, 0.70f, 0.80f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.28f, 0.48f, 0.76f, 1.00f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.32f, 0.56f, 0.88f, 1.00f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.42f, 0.66f, 0.96f, 1.00f);
    c[ImGuiCol_CheckMark] = ImVec4(0.42f, 0.68f, 0.98f, 1.00f);
    c[ImGuiCol_Separator] = ImVec4(0.24f, 0.27f, 0.32f, 0.85f);
    c[ImGuiCol_Text] = ImVec4(0.92f, 0.94f, 0.97f, 1.00f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.58f, 0.64f, 1.00f);
}

#ifdef _WIN32
std::string OpenNativeFileDialog(GLFWwindow* /*window*/, const char* filter, const char* title) {
    char fileBuffer[512] = {};
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = fileBuffer;
    ofn.nMaxFile = sizeof(fileBuffer);
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) {
        return std::string(fileBuffer);
    }
    return {};
}
#endif

}  // namespace

Application::~Application() {
    Shutdown();
}

std::string Application::ResolveResourcePath(const std::string& relativeOrAbsolutePath) {
    if (relativeOrAbsolutePath.empty()) {
        return {};
    }

    const std::filesystem::path p(relativeOrAbsolutePath);
    if (p.is_absolute() || std::filesystem::exists(p)) {
        return p.string();
    }

#ifdef SPLINE_SOURCE_DIR
    const std::filesystem::path fromSource = std::filesystem::path(SPLINE_SOURCE_DIR) / p;
    if (std::filesystem::exists(fromSource)) {
        return fromSource.string();
    }
#endif

    return relativeOrAbsolutePath;
}

bool Application::Initialize(const AppLaunchConfig& config, std::string& errorMessage) {
    if (!glfwInit()) {
        errorMessage = "Failed to initialize GLFW.";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    m_window = glfwCreateWindow(1400, 900, "Spline Geometry Studio", nullptr, nullptr);
    if (!m_window) {
        errorMessage = "Failed to create OpenGL 3.3 Core GLFW window.";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(m_window, this);
    glfwSetScrollCallback(m_window, ScrollCallback);
    glfwSetFramebufferSizeCallback(m_window, FramebufferSizeCallback);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        errorMessage = "Failed to initialize GLAD OpenGL 3.3 function loader.";
        Shutdown();
        return false;
    }

    glEnable(GL_MULTISAMPLE);

    const std::string shaderDir = ResolveResourcePath("shaders");
    if (!m_renderer.Initialize(shaderDir, errorMessage)) {
        Shutdown();
        return false;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ApplyStudioTheme();

    if (!ImGui_ImplGlfw_InitForOpenGL(m_window, true)) {
        errorMessage = "Failed to initialize Dear ImGui GLFW backend.";
        Shutdown();
        return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 330 core")) {
        errorMessage = "Failed to initialize Dear ImGui OpenGL3 backend.";
        Shutdown();
        return false;
    }
    m_imguiInitialized = true;

    m_width = std::max(config.width, 0.01f);
    m_samplesPerSegment = std::max(config.samplesPerSegment, 1);
    m_textureTiling = std::max(config.textureTiling, 0.05f);
    m_renderOptions.mode = config.initialMode;
    m_autoScreenshotPath = config.autoScreenshotPath;
    m_exitAfterScreenshot = config.exitAfterScreenshot;
    m_includeUiInScreenshot = config.includeUiInScreenshot;

    m_pointsPath = ResolveResourcePath(config.pointsPath);
    m_texturePath = ResolveResourcePath(config.texturePath);
    CopyPathToBuffer(m_pointsPath, m_pointsPathBuf, sizeof(m_pointsPathBuf));
    CopyPathToBuffer(m_texturePath, m_texturePathBuf, sizeof(m_texturePathBuf));

    if (!ReloadControlPoints(m_pointsPath, true)) {
        errorMessage = m_statusMessage;
        Shutdown();
        return false;
    }

    if (!m_texturePath.empty() && !ReloadTexture(m_texturePath)) {
        errorMessage = m_statusMessage;
        Shutdown();
        return false;
    }

    m_fpsTimer = glfwGetTime();
    return true;
}

bool Application::ReloadControlPoints(const std::string& path, bool refitCamera) {
    const std::string resolved = ResolveResourcePath(path);
    const ParseResult parsed = InputParser::ParseFile(resolved);
    if (!parsed.success) {
        m_statusMessage = parsed.errorMessage;
        m_statusIsError = true;
        return false;
    }

    m_controlPoints = parsed.points;
    m_pointsPath = resolved;
    CopyPathToBuffer(m_pointsPath, m_pointsPathBuf, sizeof(m_pointsPathBuf));

    if (!RebuildGeometry(refitCamera)) {
        return false;
    }

    if (!parsed.warningMessage.empty()) {
        m_statusMessage = parsed.warningMessage;
        m_statusIsError = false;
    } else {
        m_statusMessage = "Loaded " + std::to_string(m_controlPoints.size()) + " control points.";
        m_statusIsError = false;
    }
    return true;
}

bool Application::ReloadTexture(const std::string& path) {
    const std::string resolved = ResolveResourcePath(path);
    std::string texError;
    if (!m_texture.LoadFromFile(resolved, texError)) {
        m_statusMessage = texError;
        m_statusIsError = true;
        return false;
    }

    m_texturePath = resolved;
    CopyPathToBuffer(m_texturePath, m_texturePathBuf, sizeof(m_texturePathBuf));
    m_statusMessage = "Loaded texture (" + std::to_string(m_texture.Width()) + "x" +
                      std::to_string(m_texture.Height()) + ", " +
                      std::to_string(m_texture.Channels()) + " ch).";
    m_statusIsError = false;
    return true;
}

bool Application::RebuildGeometry(bool refitCamera) {
    std::string err;
    if (!m_spline.Build(m_controlPoints, m_samplesPerSegment, err)) {
        m_statusMessage = err;
        m_statusIsError = true;
        return false;
    }

    if (!m_mesh.BuildFromSpline(m_spline, m_width, m_textureTiling, err)) {
        m_statusMessage = err;
        m_statusIsError = true;
        return false;
    }

    m_renderer.UploadGeometry(m_spline, m_mesh);

    if (refitCamera && m_mesh.IsValid()) {
        m_camera.FitBounds(m_mesh.Stats().boundsMin, m_mesh.Stats().boundsMax);
    }
    return true;
}

int Application::Run() {
    if (!m_window) {
        return 1;
    }

    while (!glfwWindowShouldClose(m_window)) {
        glfwPollEvents();

        int winW = 0;
        int winH = 0;
        int fbW = 0;
        int fbH = 0;
        glfwGetWindowSize(m_window, &winW, &winH);
        glfwGetFramebufferSize(m_window, &fbW, &fbH);

        if (winW <= 0 || winH <= 0 || fbW <= 0 || fbH <= 0) {
            continue;
        }

        m_dpiScaleX = static_cast<float>(fbW) / static_cast<float>(winW);
        m_dpiScaleY = static_cast<float>(fbH) / static_cast<float>(winH);

        const int sidebarPx = std::min(static_cast<int>(m_sidebarWidthCss * m_dpiScaleX), fbW - 64);
        m_viewportX = std::max(sidebarPx, 0);
        m_viewportY = 0;
        m_viewportW = std::max(fbW - m_viewportX, 1);
        m_viewportH = std::max(fbH, 1);
        m_camera.SetAspectRatio(static_cast<float>(m_viewportW) / static_cast<float>(m_viewportH));

        if (m_renderedFrameCount == 0 && m_mesh.IsValid()) {
            m_camera.FitBounds(m_mesh.Stats().boundsMin, m_mesh.Stats().boundsMax);
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        RenderUi(winW, winH);
        ImGui::Render();

        const ImGuiIO& io = ImGui::GetIO();
        double cursorX = 0.0;
        double cursorY = 0.0;
        glfwGetCursorPos(m_window, &cursorX, &cursorY);
        const bool leftDown = glfwGetMouseButton(m_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        const bool midDown = glfwGetMouseButton(m_window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;
        UpdateMousePan(cursorX, cursorY, (leftDown || midDown) && !io.WantCaptureMouse);

        glViewport(0, 0, fbW, fbH);
        glClearColor(0.11f, 0.12f, 0.14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        m_renderer.Render(
            m_viewportX,
            m_viewportY,
            m_viewportW,
            m_viewportH,
            m_camera,
            m_texture.IsValid() ? &m_texture : nullptr,
            m_renderOptions);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        ++m_renderedFrameCount;
        if (!m_pendingManualScreenshotPath.empty()) {
            std::string msg;
            const bool ok = SaveScreenshotPng(m_pendingManualScreenshotPath, m_includeUiInScreenshot, msg);
            m_screenshotStatus = msg;
            m_screenshotStatusIsError = !ok;
            m_pendingManualScreenshotPath.clear();
        }

        if (!m_autoScreenshotPath.empty() && m_renderedFrameCount == 2) {
            std::string msg;
            const bool ok = SaveScreenshotPng(m_autoScreenshotPath, m_includeUiInScreenshot, msg);
            m_screenshotStatus = msg;
            m_screenshotStatusIsError = !ok;
            if (!ok) {
                std::cerr << msg << "\n";
                if (m_exitAfterScreenshot) {
                    m_exitCode = 1;
                }
            }
            m_autoScreenshotPath.clear();
            if (m_exitAfterScreenshot) {
                glfwSetWindowShouldClose(m_window, GLFW_TRUE);
            }
        }

        glfwSwapBuffers(m_window);

        ++m_fpsFrames;
        const double now = glfwGetTime();
        const double elapsed = now - m_fpsTimer;
        if (elapsed >= 0.5) {
            m_currentFps = static_cast<float>(static_cast<double>(m_fpsFrames) / elapsed);
            m_fpsTimer = now;
            m_fpsFrames = 0;
        } else if (m_currentFps <= 0.0f && io.DeltaTime > 0.0f) {
            m_currentFps = 1.0f / io.DeltaTime;
        }
    }

    return m_exitCode;
}

void Application::RenderUi(int /*windowWidth*/, int windowHeight) {
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(m_sidebarWidthCss, static_cast<float>(windowHeight)), ImGuiCond_Always);

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar;

    ImGui::Begin("Spline Geometry Studio", nullptr, flags);

    ImGui::TextColored(ImVec4(0.45f, 0.72f, 0.98f, 1.0f), "SPLINE GEOMETRY STUDIO");
    ImGui::TextDisabled("Catmull-Rom Ribbon Extrusion (OpenGL 3.3)");
    ImGui::Separator();

    // --- Input Configuration ---
    if (ImGui::CollapsingHeader("Input Configuration", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextUnformatted("Control Points File (.txt)");
        ImGui::SetNextItemWidth(-76.0f);
        ImGui::InputText("##PointsPath", m_pointsPathBuf, sizeof(m_pointsPathBuf));
        ImGui::SameLine();
        if (ImGui::Button("Browse##Pts", ImVec2(-1.0f, 0.0f))) {
#ifdef _WIN32
            const std::string chosen = OpenNativeFileDialog(
                m_window, "Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0", "Select Control Points File");
            if (!chosen.empty()) {
                CopyPathToBuffer(chosen, m_pointsPathBuf, sizeof(m_pointsPathBuf));
                ReloadControlPoints(chosen, true);
            }
#endif
        }

        ImGui::TextUnformatted("Texture File (PNG / JPEG)");
        ImGui::SetNextItemWidth(-76.0f);
        ImGui::InputText("##TexPath", m_texturePathBuf, sizeof(m_texturePathBuf));
        ImGui::SameLine();
        if (ImGui::Button("Browse##Tex", ImVec2(-1.0f, 0.0f))) {
#ifdef _WIN32
            const std::string chosen = OpenNativeFileDialog(
                m_window, "Image Files (*.png;*.jpg;*.jpeg)\0*.png;*.jpg;*.jpeg\0All Files (*.*)\0*.*\0", "Select Texture File");
            if (!chosen.empty()) {
                CopyPathToBuffer(chosen, m_texturePathBuf, sizeof(m_texturePathBuf));
                ReloadTexture(chosen);
            }
#endif
        }

        ImGui::TextUnformatted("Geometry Width");
        bool geometryChanged = false;
        ImGui::SetNextItemWidth(-95.0f);
        if (ImGui::SliderFloat("##WidthSlider", &m_width, 0.05f, 3.00f, "%.2f")) {
            geometryChanged = true;
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::InputFloat("##WidthInput", &m_width, 0.0f, 0.0f, "%.3f")) {
            m_width = std::clamp(m_width, 0.01f, 50.0f);
            geometryChanged = true;
        }

        ImGui::TextUnformatted("Samples / Segment");
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::SliderInt("##SamplesPerSegment", &m_samplesPerSegment, 2, 128)) {
            geometryChanged = true;
        }

        ImGui::TextUnformatted("Texture Tiling");
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::SliderFloat("##TextureTiling", &m_textureTiling, 0.10f, 8.00f, "%.2f")) {
            geometryChanged = true;
        }

        if (geometryChanged) {
            RebuildGeometry(false);
        }

        if (ImGui::Button("Reload Inputs", ImVec2(-1.0f, 0.0f))) {
            const bool ptsOk = ReloadControlPoints(m_pointsPathBuf, true);
            if (ptsOk && std::strlen(m_texturePathBuf) > 0) {
                ReloadTexture(m_texturePathBuf);
            }
        }
    }

    // --- Rendering Controls ---
    if (ImGui::CollapsingHeader("Rendering Controls", ImGuiTreeNodeFlags_DefaultOpen)) {
        int modeInt = static_cast<int>(m_renderOptions.mode);
        ImGui::RadioButton("Spline Mode", &modeInt, static_cast<int>(RenderMode::Spline));
        ImGui::RadioButton("Wireframe Mode", &modeInt, static_cast<int>(RenderMode::Wireframe));
        ImGui::RadioButton("Textured Mode", &modeInt, static_cast<int>(RenderMode::Textured));
        ImGui::RadioButton("Combined Mode", &modeInt, static_cast<int>(RenderMode::Combined));
        m_renderOptions.mode = static_cast<RenderMode>(modeInt);

        ImGui::Spacing();
        ImGui::Checkbox("Show Control Points", &m_renderOptions.showControlPoints);
        ImGui::Checkbox("Show Spline Centreline", &m_renderOptions.showSplineCenterline);
        ImGui::Checkbox("Show Coordinate Grid", &m_renderOptions.showGrid);
        if (m_renderOptions.mode == RenderMode::Combined) {
            ImGui::Checkbox("Show Wireframe Overlay", &m_renderOptions.showWireframeOverlay);
        }
    }

    // --- Camera Controls ---
    if (ImGui::CollapsingHeader("Camera Controls", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextDisabled("Scroll: Zoom   |   Drag: Pan");
        if (ImGui::Button("Fit Geometry", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 4.0f, 0.0f))) {
            if (m_mesh.IsValid()) {
                m_camera.FitBounds(m_mesh.Stats().boundsMin, m_mesh.Stats().boundsMax);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset Camera", ImVec2(-1.0f, 0.0f))) {
            m_camera.ResetToFitted();
        }
    }

    // --- Geometry Statistics ---
    if (ImGui::CollapsingHeader("Geometry Statistics", ImGuiTreeNodeFlags_DefaultOpen)) {
        const auto& stats = m_mesh.Stats();
        ImGui::Columns(2, "StatsCols", false);
        ImGui::SetColumnWidth(0, 175.0f);

        auto row = [](const char* label, const std::string& val) {
            ImGui::TextDisabled("%s", label);
            ImGui::NextColumn();
            ImGui::TextUnformatted(val.c_str());
            ImGui::NextColumn();
        };

        row("Control Points:", std::to_string(m_spline.ControlPoints().size()));
        row("Sampled Points:", std::to_string(m_spline.Samples().size()));
        row("Mesh Vertices:", std::to_string(stats.vertexCount));
        row("Triangles:", std::to_string(stats.triangleCount));

        std::ostringstream lenStr;
        lenStr << std::fixed << std::setprecision(3) << m_spline.TotalLength();
        row("Total Spline Length:", lenStr.str());

        std::ostringstream widthStr;
        widthStr << std::fixed << std::setprecision(3) << m_width;
        row("Geometry Width:", widthStr.str());

        std::ostringstream fpsStr;
        fpsStr << std::fixed << std::setprecision(1) << m_currentFps;
        row("FPS:", fpsStr.str());

        ImGui::Columns(1);

        if (stats.hasOverlapWarning) {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.74f, 0.25f, 1.0f));
            ImGui::TextWrapped("Warning: %s", stats.warningMessage.c_str());
            ImGui::PopStyleColor();
        }
    }

    // --- Export ---
    if (ImGui::CollapsingHeader("Export", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Include UI Panel in Screenshot", &m_includeUiInScreenshot);
        if (ImGui::Button("Export Screenshot (PNG)", ImVec2(-1.0f, 0.0f))) {
            m_pendingManualScreenshotPath = GenerateDefaultScreenshotPath();
        }
        if (!m_screenshotStatus.empty()) {
            const ImVec4 col = m_screenshotStatusIsError
                                   ? ImVec4(0.95f, 0.38f, 0.38f, 1.0f)
                                   : ImVec4(0.42f, 0.85f, 0.55f, 1.0f);
            ImGui::PushStyleColor(ImGuiCol_Text, col);
            ImGui::TextWrapped("%s", m_screenshotStatus.c_str());
            ImGui::PopStyleColor();
        }
    }

    if (!m_statusMessage.empty()) {
        ImGui::Separator();
        const ImVec4 col = m_statusIsError
                               ? ImVec4(0.95f, 0.38f, 0.38f, 1.0f)
                               : ImVec4(0.68f, 0.82f, 0.98f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, col);
        ImGui::TextWrapped("%s", m_statusMessage.c_str());
        ImGui::PopStyleColor();
    }

    ImGui::End();
}

std::string Application::GenerateDefaultScreenshotPath() const {
    const std::filesystem::path dir = ResolveResourcePath("screenshots");
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);

    const auto now = std::chrono::system_clock::now();
    const std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm localTm{};
#ifdef _WIN32
    localtime_s(&localTm, &nowTime);
#else
    localtime_r(&nowTime, &localTm);
#endif
    char timeBuf[32]{};
    std::strftime(timeBuf, sizeof(timeBuf), "%Y%m%d_%H%M%S", &localTm);

    std::filesystem::path candidate = dir / ("spline_studio_" + std::string(timeBuf) + ".png");
    int suffix = 1;
    while (std::filesystem::exists(candidate)) {
        candidate = dir / ("spline_studio_" + std::string(timeBuf) + "_" + std::to_string(suffix++) + ".png");
    }
    return candidate.string();
}

bool Application::SaveScreenshotPng(const std::string& outputPath, bool includeUi, std::string& outMessage) {
    const std::filesystem::path outFs(outputPath);
    if (outFs.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(outFs.parent_path(), ec);
        if (ec) {
            outMessage = "Failed to create screenshot directory: " + ec.message();
            return false;
        }
    }

    int fbW = 0;
    int fbH = 0;
    glfwGetFramebufferSize(m_window, &fbW, &fbH);

    const int readX = includeUi ? 0 : m_viewportX;
    const int readY = includeUi ? 0 : m_viewportY;
    const int readW = includeUi ? fbW : m_viewportW;
    const int readH = includeUi ? fbH : m_viewportH;

    if (readW <= 0 || readH <= 0) {
        outMessage = "Cannot capture screenshot: invalid framebuffer dimensions.";
        return false;
    }

    std::vector<unsigned char> pixels(static_cast<std::size_t>(readW) * static_cast<std::size_t>(readH) * 4u);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(readX, readY, readW, readH, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    stbi_flip_vertically_on_write(1);
    const int ok = stbi_write_png(outputPath.c_str(), readW, readH, 4, pixels.data(), readW * 4);
    if (!ok) {
        outMessage = "Failed to write PNG screenshot to: " + outputPath;
        return false;
    }

    outMessage = "Saved screenshot: " + outputPath;
    return true;
}

void Application::HandleMouseScroll(double yOffset) {
    if (!m_imguiInitialized || ImGui::GetIO().WantCaptureMouse) {
        return;
    }

    double cursorX = 0.0;
    double cursorY = 0.0;
    glfwGetCursorPos(m_window, &cursorX, &cursorY);

    const float fbCursorX = static_cast<float>(cursorX) * m_dpiScaleX;
    const float fbCursorY = static_cast<float>(cursorY) * m_dpiScaleY;

    if (fbCursorX < static_cast<float>(m_viewportX)) {
        return;
    }

    int fbW = 0;
    int fbH = 0;
    glfwGetFramebufferSize(m_window, &fbW, &fbH);

    const float localX = fbCursorX - static_cast<float>(m_viewportX);
    const float localY = static_cast<float>(fbH) - fbCursorY - static_cast<float>(m_viewportY);

    const float ndcX = (2.0f * localX / static_cast<float>(m_viewportW)) - 1.0f;
    const float ndcY = (2.0f * localY / static_cast<float>(m_viewportH)) - 1.0f;

    const float zoomFactor = (yOffset > 0.0) ? 0.88f : 1.136f;
    m_camera.ZoomAtNdc(zoomFactor, glm::vec2(ndcX, ndcY));
}

void Application::UpdateMousePan(double cursorX, double cursorY, bool mouseDownInViewport) {
    const float fbCursorX = static_cast<float>(cursorX) * m_dpiScaleX;
    const bool insideViewport = fbCursorX >= static_cast<float>(m_viewportX);

    if (mouseDownInViewport && insideViewport) {
        if (!m_isPanning) {
            m_isPanning = true;
            m_lastMouseX = cursorX;
            m_lastMouseY = cursorY;
        } else {
            const float dx = static_cast<float>(cursorX - m_lastMouseX) * m_dpiScaleX;
            const float dy = static_cast<float>(cursorY - m_lastMouseY) * m_dpiScaleY;
            m_camera.PanPixels(dx, dy, static_cast<float>(m_viewportW), static_cast<float>(m_viewportH));
            m_lastMouseX = cursorX;
            m_lastMouseY = cursorY;
        }
    } else {
        m_isPanning = false;
    }
}

void Application::ScrollCallback(GLFWwindow* window, double /*xOffset*/, double yOffset) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (app) {
        app->HandleMouseScroll(yOffset);
    }
}

void Application::FramebufferSizeCallback(GLFWwindow* /*window*/, int /*width*/, int /*height*/) {
    // Viewport dimensions and camera aspect ratio are updated continuously in Run().
}

void Application::Shutdown() {
    m_texture.Destroy();
    m_renderer.Shutdown();

    if (m_imguiInitialized) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        m_imguiInitialized = false;
    }

    if (m_window) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
        glfwTerminate();
    }
}

}  // namespace spline_studio

