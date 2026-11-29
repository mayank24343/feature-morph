#version 330 core

in vec2 vTexCoord;
out vec4 FragColor;

const int MAX_LINES = 64;

uniform sampler2D uInputImage;
uniform vec2 uImageSize;

uniform int uLineCount;
uniform vec2 uReferenceP[MAX_LINES];
uniform vec2 uReferenceQ[MAX_LINES];
uniform vec2 uTargetP[MAX_LINES];
uniform vec2 uTargetQ[MAX_LINES];

uniform float uA;
uniform float uB;
uniform float uP;

void main() {
    // Output pixel in top-left-origin image-space coordinates.
    vec2 X = vec2(
        vTexCoord.x * uImageSize.x,
        (1.0 - vTexCoord.y) * uImageSize.y
    );

    vec2 displacementSum = vec2(0.0);
    float weightSum = 0.0;

    for (int i = 0; i < uLineCount; ++i) {
        vec2 P = uReferenceP[i];
        vec2 Q = uReferenceQ[i];
        vec2 P2 = uTargetP[i];
        vec2 Q2 = uTargetQ[i];

        vec2 D = Q - P;
        vec2 D2 = Q2 - P2;

        float lengthSquared = dot(D, D);
        float targetLength = length(D2);

        // Skip degenerate line pairs.
        if (lengthSquared <= 1e-12 || targetLength <= 1e-6) {
            continue;
        }

        float lineLength = sqrt(lengthSquared);
        vec2 relative = X - P;

        float u = dot(relative, D) / lengthSquared;
        vec2 perpendicular = vec2(-D.y, D.x);
        float v = dot(relative, perpendicular) / lineLength;

        vec2 targetPerpendicular = vec2(-D2.y, D2.x);
        vec2 mapped = P2
                    + u * D2
                    + (v / targetLength) * targetPerpendicular;

        // Euclidean distance to the finite reference segment.
        float distanceToSegment;
        if (u < 0.0) {
            distanceToSegment = length(X - P);
        } else if (u > 1.0) {
            distanceToSegment = length(X - Q);
        } else {
            distanceToSegment = abs(v);
        }

        float denominator = uA + distanceToSegment;
        if (denominator <= 0.0) {
            continue;
        }

        float weight = pow(lineLength, uP)
                     / pow(denominator, uB);

        if (isnan(weight) || isinf(weight) || weight <= 0.0) {
            continue;
        }

        displacementSum += weight * (mapped - X);
        weightSum += weight;
    }

    // No valid line contributions: identity mapping.
    vec2 sourcePoint = X;
    if (weightSum > 1e-20) {
        sourcePoint += displacementSum / weightSum;
    }

    // Convert source image-space pixel coordinates back to UVs.
    vec2 sourceUV = vec2(
        sourcePoint.x / uImageSize.x,
        1.0 - sourcePoint.y / uImageSize.y
    );

    FragColor = texture(uInputImage, sourceUV);
}
