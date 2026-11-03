cmake_minimum_required(VERSION 3.16)
project(FeatureMorph LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenGL REQUIRED)

# ---- GLFW ----
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/glfw)

# ---- GLM (header-only) ----
add_subdirectory(third_party/glm)

# ---- GLAD ----
add_library(glad STATIC third_party/glad/src/glad.c)
target_include_directories(glad PUBLIC third_party/glad/include)

# ---- Dear ImGui (core + GLFW/OpenGL3 backends) ----
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)
add_library(imgui STATIC
  ${IMGUI_DIR}/imgui.cpp
  ${IMGUI_DIR}/imgui_draw.cpp
  ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/imgui_demo.cpp
  ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
  ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw)

# ---- STB (header-only) ----
add_library(stb INTERFACE)
target_include_directories(stb INTERFACE third_party/stb)

# ---- Application ----
add_executable(feature_morph
  src/main.cpp
  src/Image.cpp
  src/LineInterpolator.cpp
  src/ImageWarper.cpp
  src/CrossDissolver.cpp)

target_include_directories(feature_morph PRIVATE include)
target_link_libraries(feature_morph PRIVATE glad glfw glm::glm imgui stb OpenGL::GL)

# Dev-time absolute paths so the exe runs from any working directory
target_compile_definitions(feature_morph PRIVATE
  MORPH_SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders"
  MORPH_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets"
  MORPH_OUTPUT_DIR="${CMAKE_SOURCE_DIR}/output")

if(MSVC)
  target_compile_options(feature_morph PRIVATE /W4)
else()
  target_compile_options(feature_morph PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(APPLE)
  target_compile_definitions(feature_morph PRIVATE GL_SILENCE_DEPRECATION)
endif()