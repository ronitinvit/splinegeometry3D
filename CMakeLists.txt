cmake_minimum_required(VERSION 3.16)
project(SplineGeometryStudio VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compatibility floor for third-party subprojects on CMake 4.x
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Compatibility policy floor for dependencies" FORCE)

include(FetchContent)
include(CTest)

# Dependencies
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)

set(GLAD_PROFILE "core" CACHE STRING "" FORCE)
set(GLAD_API "gl=3.3" CACHE STRING "" FORCE)
set(GLAD_GENERATOR "c" CACHE STRING "" FORCE)
set(GLAD_NO_LOADER OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v0.1.36
    GIT_SHALLOW TRUE
)

set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.8
    GIT_SHALLOW TRUE
)

FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799
)

FetchContent_MakeAvailable(glfw glad glm imgui stb)

# Dear ImGui static library (GLFW + OpenGL 3.3 backend)
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC glfw)

# Header-only stb target
add_library(stb_headers INTERFACE)
target_include_directories(stb_headers INTERFACE ${stb_SOURCE_DIR})

# Core geometry library (OpenGL-independent)
add_library(SplineCore STATIC
    src/InputParser.cpp
    src/Spline.cpp
    src/Mesh.cpp
)
target_include_directories(SplineCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(SplineCore PUBLIC glm::glm)

# Desktop application
add_executable(SplineGeometry
    src/main.cpp
    src/Application.cpp
    src/Camera.cpp
    src/Renderer.cpp
    src/Shader.cpp
    src/Texture.cpp
    src/stb_impl.cpp
)
target_include_directories(SplineGeometry PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(SplineGeometry PRIVATE
    SplineCore
    glfw
    glad
    imgui
    stb_headers
)
target_compile_definitions(SplineGeometry PRIVATE
    SPLINE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

if(WIN32)
    target_link_libraries(SplineGeometry PRIVATE opengl32 comdlg32)
endif()

if(MSVC)
    target_compile_options(SplineCore PRIVATE /W4 /permissive-)
    target_compile_options(SplineGeometry PRIVATE /W4 /permissive-)
else()
    target_compile_options(SplineCore PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(SplineGeometry PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(MINGW)
    target_link_options(SplineGeometry PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# Unit tests
if(BUILD_TESTING)
    add_executable(SplineTests
        tests/test_geometry.cpp
    )
    target_link_libraries(SplineTests PRIVATE SplineCore)
    target_compile_definitions(SplineTests PRIVATE
        SPLINE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )
    if(MINGW)
        target_link_options(SplineTests PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    add_test(NAME GeometryUnitTests COMMAND SplineTests)
endif()

