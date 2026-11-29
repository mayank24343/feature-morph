#version 330 core

in vec2 vTexCoord;
out vec4 FragColor;

const int MAX_LINES = 64;

uniform sampler2D uImageA;
uniform sampler2D uImageB;
uniform vec2 uImageSize; // shared morph canvas
uniform vec2 uImageASize;
uniform vec2 uImageBSize;
uniform vec2 uOffsetA;
uniform vec2 uOffsetB;
uniform int uLineCount;
uniform float uMorphTime;
uniform float uA;
uniform float uB;
uniform float uP;

uniform vec2 uReferenceP[MAX_LINES];
uniform vec2 uReferenceQ[MAX_LINES];
uniform vec2 uImageAP[MAX_LINES];
uniform vec2 uImageAQ[MAX_LINES];
uniform vec2 uImageBP[MAX_LINES];
uniform vec2 uImageBQ[MAX_LINES];

// Compute the inverse map from an output pixel X in intermediate geometry
// to the corresponding sample position in one endpoint image.
vec2 mapToEndpoint(vec2 X, bool useImageA) {
    vec2 displacementSum = vec2(0.0);
    float weightSum = 0.0;

    for (int i = 0; i < uLineCount; ++i) {
        vec2 P = uReferenceP[i];
        vec2 Q = uReferenceQ[i];
        vec2 P2 = useImageA ? uImageAP[i] : uImageBP[i];
        vec2 Q2 = useImageA ? uImageAQ[i] : uImageBQ[i];

        vec2 D = Q - P;
        vec2 D2 = Q2 - P2;
        float lengthSquared = dot(D, D);
        float targetLength = length(D2);
        if (lengthSquared <= 1e-12 || targetLength <= 1e-6) {
            continue;
        }

        float lineLength = sqrt(lengthSquared);
        vec2 relative = X - P;
        float u = dot(relative, D) / lengthSquared;
        vec2 perpendicular = vec2(-D.y, D.x);
        float v = dot(relative, perpendicular) / lineLength;

        vec2 targetPerpendicular = vec2(-D2.y, D2.x);
        vec2 mapped = P2 + u * D2
                    + (v / targetLength) * targetPerpendicular;

        float distanceToSegment;
        if (u < 0.0) {
            distanceToSegment = length(X - P);
        } else if (u > 1.0) {
            distanceToSegment = length(X - Q);
        } else {
            distanceToSegment = abs(v);
        }

        float denominator = uA + distanceToSegment;
        if (denominator <= 0.0) continue;
        float weight = pow(lineLength, uP) / pow(denominator, uB);
        if (isnan(weight) || isinf(weight) || weight <= 0.0) continue;

        displacementSum += weight * (mapped - X);
        weightSum += weight;
    }

    return weightSum > 1e-20 ? X + displacementSum / weightSum : X;
}

vec2 imageUV(vec2 pixelPosition, vec2 imageSize) {
    return vec2(pixelPosition.x / imageSize.x,
                1.0 - pixelPosition.y / imageSize.y);
}

vec4 sampleCanvasImage(sampler2D image, vec2 canvasPosition,
                       vec2 imageSize, vec2 imageOffset) {
    vec2 localPosition = canvasPosition - imageOffset;
    if (localPosition.x < 0.0 || localPosition.y < 0.0 ||
        localPosition.x >= imageSize.x || localPosition.y >= imageSize.y) {
        return vec4(0.0, 0.0, 0.0, 1.0);
    }
    return texture(image, imageUV(localPosition, imageSize));
}

void main() {
    // All geometry uses top-left-origin image pixel coordinates.
    vec2 X = vec2(
        vTexCoord.x * uImageSize.x,
        (1.0 - vTexCoord.y) * uImageSize.y
    );

    vec2 sourceA = mapToEndpoint(X, true);
    vec2 sourceB = mapToEndpoint(X, false);

    vec4 colorA = sampleCanvasImage(uImageA, sourceA, uImageASize, uOffsetA);
    vec4 colorB = sampleCanvasImage(uImageB, sourceB, uImageBSize, uOffsetB);

    // The texture uploads are sRGB; framebuffer sRGB conversion is enabled
    // by the application, so this interpolation is performed in linear space.
    FragColor = mix(colorA, colorB, uMorphTime);
}
