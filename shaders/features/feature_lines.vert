#version 330 core

layout (location = 0) in vec2 aImagePosition;
layout (location = 1) in vec3 aColor;

uniform vec2 uImageSize;
uniform float uPointSize;

out vec3 vColor;

void main() {
    // Convert top-left-origin image pixels to OpenGL clip coordinates.
    float x = (aImagePosition.x / uImageSize.x) * 2.0 - 1.0;
    float y = 1.0 - (aImagePosition.y / uImageSize.y) * 2.0;

    gl_Position = vec4(x, y, 0.0, 1.0);
    gl_PointSize = uPointSize;

    vColor = aColor;
}
