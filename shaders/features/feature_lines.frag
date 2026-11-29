#version 330 core

in vec3 vColor;
out vec4 FragColor;

uniform bool uIsPoint;

void main() {
    // Make endpoint markers circular rather than square.
    // gl_PointCoord is only defined for point primitives.
    if (uIsPoint) {
        vec2 centered = gl_PointCoord * 2.0 - 1.0;
        if (length(centered) > 1.0) {
            discard;
        }
    }

    FragColor = vec4(vColor, 1.0);
}
