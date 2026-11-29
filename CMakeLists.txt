cmake_minimum_required(VERSION 3.20)

project(FeatureMorphing
    VERSION 0.4.0
    DESCRIPTION "Beier-Neely feature-based image morphing"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)

FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v2.0.8
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR cmake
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
    GIT_TAG master
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(glfw glm glad stb imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw)

glad_add_library(
    glad_gl_core_33
    REPRODUCIBLE
    LOADER
    API gl:core=3.3
)

add_executable(feature_morphing
    src/main.cpp
    src/core/Application.cpp
    src/core/Window.cpp
    src/editor/EditorUI.cpp
    src/graphics/Shader.cpp
    src/graphics/Texture.cpp
    src/graphics/Framebuffer.cpp
    src/graphics/FullscreenQuad.cpp
    src/graphics/FeatureLineRenderer.cpp
    src/morph/WarpMath.cpp
    src/morph/BeierNeelyWarper.cpp
    src/morph/MultiLineWarpMath.cpp
    src/morph/MultiLineBeierNeelyWarper.cpp
    src/morph/FeatureMorphRenderer.cpp
    src/features/FeatureLine.cpp
    src/features/FeatureLineSet.cpp
    src/features/FeatureLineJsonImporter.cpp
    src/features/FeatureLineJsonExporter.cpp
    src/features/LineInterpolator.cpp
)

target_include_directories(feature_morphing PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${stb_SOURCE_DIR}
)

target_compile_definitions(feature_morphing PRIVATE GLFW_INCLUDE_NONE)

target_link_libraries(feature_morphing PRIVATE
    glfw
    glm::glm
    glad_gl_core_33
    imgui
)

if(MSVC)
    target_compile_options(feature_morphing PRIVATE /W4 /permissive-)
else()
    target_compile_options(feature_morphing PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(TARGET feature_morphing POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:feature_morphing>/shaders"
)
add_custom_command(TARGET feature_morphing POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:feature_morphing>/assets"
)

# CPU-only unit tests for the geometry and interpolation layer.
include(CTest)
if(BUILD_TESTING)
    add_executable(feature_geometry_tests
        tests/test_feature_geometry.cpp
        src/features/FeatureLine.cpp
        src/features/FeatureLineSet.cpp
    src/features/FeatureLineJsonImporter.cpp
    src/features/FeatureLineJsonExporter.cpp
        src/features/LineInterpolator.cpp
        src/morph/WarpMath.cpp
        src/morph/MultiLineWarpMath.cpp
    )

    target_include_directories(feature_geometry_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(feature_geometry_tests PRIVATE glm::glm)

    if(MSVC)
        target_compile_options(feature_geometry_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(feature_geometry_tests PRIVATE
            -Wall -Wextra -Wpedantic
        )
    endif()

    add_test(NAME feature_geometry_tests COMMAND feature_geometry_tests)
endif()

add_custom_command(TARGET feature_morphing POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts"
        "$<TARGET_FILE_DIR:feature_morphing>/scripts"
)
