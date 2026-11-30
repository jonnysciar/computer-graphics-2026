// ------------------------------------------------------------
//  OMNIDIRECTIONAL SHADOWS (hardware PCF)
// ------------------------------------------------------------
// These three MUST match the C++ side
#define SHADOW_NEAR          0.1    // = ShadowMapperParams::nearPlane
#define SHADOW_FAR           100.0  // = ShadowMapperParams::farPlane
#define SHADOW_GUARD_TEXELS  4.0    // = ShadowMapper::GuardTexels

const float SHADOW_BIAS = 0.05;
const float SHADOW_NORMAL_OFFSET = 0.05;
const float LIGHT_CUTOFF = 1e-4; // lights contributing less than this are skipped

const float SHADOW_A = SHADOW_FAR / (SHADOW_FAR - SHADOW_NEAR);
const float SHADOW_B = -SHADOW_FAR * SHADOW_NEAR / (SHADOW_FAR - SHADOW_NEAR);

// uvScale = 0.5 * guard, loop-invariant, computed once per fragment by the caller
float computeShadow(vec3 fragPos, int li, vec3 lPos, vec3 Ng, vec3 L, float NdotLg, float uvScale) {
    vec3 d = (fragPos + Ng * SHADOW_NORMAL_OFFSET * (1.0 - NdotLg)) - lPos;
    float bias = SHADOW_BIAS * (2.0 - NdotLg);

    vec3 a = abs(d);
    int face;
    float sc;
    float tc;
    float ma;
    if (a.x >= a.y && a.x >= a.z) {
        ma = a.x;
        if (d.x > 0.0) {
            face = 0;
            sc = -d.z;
            tc = -d.y;
        }
        else {
            face = 1;
            sc = d.z;
            tc = -d.y;
        }
    } else if (a.y >= a.z) {
        ma = a.y;
        if (d.y > 0.0) {
            face = 2;
            sc = d.x;
            tc = d.z;
        }
        else {
            face = 3;
            sc = d.x;
            tc = -d.z;
        }
    } else {
        ma = a.z;
        if (d.z > 0.0) {
            face = 4;
            sc = d.x;
            tc = -d.y;
        }
        else {
            face = 5;
            sc = -d.x;
            tc = -d.y;
        }
    }

    float zf = ma - bias;
    if (zf >= SHADOW_FAR || zf <= SHADOW_NEAR) return 1.0;
    float ref = SHADOW_A + SHADOW_B / zf;

    vec2 uv = uvScale * vec2(sc, tc) / ma + 0.5;
    return texture(shadowMaps, vec4(uv, float(li * 6 + face), ref));
}