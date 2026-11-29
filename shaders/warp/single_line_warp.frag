#version 330 core

in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D uInputImage;
uniform vec2 uImageSize;

uniform vec2 uReferenceP;
uniform vec2 uReferenceQ;

uniform vec2 uTargetP;
uniform vec2 uTargetQ;

void main() {
    // vTexCoord has OpenGL's bottom-left origin.
    // Convert to our top-left-origin image-space pixel coordinates.
    vec2 outputPoint = vec2(
        vTexCoord.x * uImageSize.x,
        (1.0 - vTexCoord.y) * uImageSize.y
    );

    vec2 referenceDirection = uReferenceQ - uReferenceP;
    vec2 targetDirection = uTargetQ - uTargetP;

    float referenceLengthSquared = dot(
        referenceDirection, referenceDirection
    );
    float targetLength = length(targetDirection);

    // Degenerate lines are rejected on the CPU before this shader is called.
    float referenceLength = sqrt(referenceLengthSquared);

    vec2 relative = outputPoint - uReferenceP;

    // Coordinates of outputPoint relative to reference line.
    float u = dot(relative, referenceDirection)
            / referenceLengthSquared;

    vec2 referencePerpendicular = vec2(
        -referenceDirection.y,
         referenceDirection.x
    );

    float v = dot(relative, referencePerpendicular)
            / referenceLength;

    // Reconstruct the corresponding point in the input image.
    vec2 targetPerpendicular = vec2(
        -targetDirection.y,
         targetDirection.x
    );

    vec2 inputPoint = uTargetP
                    + u * targetDirection
                    + (v / targetLength) * targetPerpendicular;

    // Convert top-left-origin pixel coordinates back to texture UVs.
    vec2 inputUV = vec2(
        inputPoint.x / uImageSize.x,
        1.0 - inputPoint.y / uImageSize.y
    );

    // GL_CLAMP_TO_EDGE is also configured on the input texture.
    FragColor = texture(uInputImage, inputUV);
}
