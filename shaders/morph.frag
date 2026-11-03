#version 330 core
// Beier-Neely reverse-mapping warp. For each destination pixel X, find the
// source location X' using a weighted average of per-line displacements.

#define MAX_LINES 64   // keep in sync with ImageWarper::kMaxLines

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uSource;
uniform vec2  uResolution;          // image size in pixels
uniform int   uNumLines;
uniform vec4  uDstLines[MAX_LINES]; // (Px, Py, Qx, Qy): lines in the destination (intermediate) frame
uniform vec4  uSrcLines[MAX_LINES]; // (P'x, P'y, Q'x, Q'y): corresponding lines in the source image
uniform float uA;                   // weight param a
uniform float uB;                   // weight param b
uniform float uP;                   // weight param p

vec2 perp(vec2 v) { return vec2(-v.y, v.x); }  // must be used consistently

void main() {
    vec2 X = vUV * uResolution;     // pixel coords, origin bottom-left

    vec2  dsum = vec2(0.0);
    float wsum = 0.0;

    for (int i = 0; i < uNumLines; ++i) {
        vec2 P  = uDstLines[i].xy, Q  = uDstLines[i].zw;
        vec2 Ps = uSrcLines[i].xy, Qs = uSrcLines[i].zw;

        vec2  PQ  = Q - P;
        vec2  PQs = Qs - Ps;
        float len2  = max(dot(PQ, PQ), 1e-8);
        float len   = sqrt(len2);
        float lens  = max(length(PQs), 1e-8);

        // eq. 1, 2: position along the line (u) and perpendicular distance (v)
        float u = dot(X - P, PQ) / len2;
        float v = dot(X - P, perp(PQ)) / len;

        // eq. 3: corresponding point in the source image
        vec2 Xi = Ps + u * PQs + v * perp(PQs) / lens;

        vec2 Di = Xi - X;

        // shortest distance from X to the segment PQ
        float dist = (u < 0.0) ? length(X - P)
                   : (u > 1.0) ? length(X - Q)
                   : abs(v);

        // eq. 4: weight = (length^p / (a + dist))^b
        float w = pow(pow(len, uP) / (uA + dist), uB);

        dsum += Di * w;
        wsum += w;
    }

    vec2 Xs = (uNumLines > 0) ? X + dsum / max(wsum, 1e-8) : X;
    FragColor = texture(uSource, Xs / uResolution);
    // TODO: optional debug output (source-pixel visualisation) and
    //       UBO/texture-buffer storage if you need > MAX_LINES.
}