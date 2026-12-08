#version 450
#extension GL_ARB_separate_shader_objects : enable

struct StaticPointLight {
    vec4 position; // xyz: position 
    vec4 color; // rgb: color, a: g params
};

const int MAX_STATIC_LIGHTS = 128;

layout(set = 0, binding = 0) uniform BakeUniforms {
    vec4 params; // x: lights count, y: enable shadows
    StaticPointLight lights[MAX_STATIC_LIGHTS];
} ubo;

layout(set = 0, binding = 1) uniform sampler2DArrayShadow shadowMaps;
layout(set = 0, binding = 2) uniform sampler2DArrayShadow doorShadowMaps;

layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNorm;

layout(location = 0) out vec4 outIrradiance;
layout(location = 1) out vec4 outDirection;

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
    return texture(shadowMaps, vec4(uv, float(li * 6 + face), ref)) *
           texture(doorShadowMaps, vec4(uv, float(li * 6 + face), ref));
}

void main() {
    vec3 N = normalize(fragNorm);

    float shadowRes  = float(textureSize(shadowMaps, 0).x);
    float uvScale    = 0.5 * (1.0 - 2.0 * SHADOW_GUARD_TEXELS / shadowRes);
    int shadowLights = textureSize(shadowMaps, 0).z / 6;

    vec3 irr = vec3(0.0);
    vec3 dirAccum = vec3(0.0);
    float wSum = 0.0;

    for (int i = 0; i < ubo.params.x; ++i) {
        vec3 lPos = ubo.lights[i].position.xyz;
        int li = int(ubo.lights[i].position.w);
        vec3 toLight = lPos - fragPos;
        float invD = inversesqrt(max(dot(toLight, toLight), 1e-8));
        vec3 L = toLight * invD;

        float NdotL = max(dot(N, L), 0.0);
        if (NdotL <= 0.0) continue;

        // same attenuation as the runtime formula
        vec3 c = ubo.lights[i].color.rgb * pow(ubo.lights[i].color.a * invD, 2.0) * NdotL;
        if (max(c.r, max(c.g, c.b)) < 1e-4) continue;

        // shadow lookup last, it is the expensive step
        float vis = 1.0;
        if (li < shadowLights && ubo.params.y > 0.0) {
            vis = computeShadow(fragPos, li, lPos, N, L, NdotL, uvScale);
            if (vis <= 0.0) continue;
        }

        vec3 e = c * vis;                                   // c already includes NdotL
        irr += e;

        float w = dot(e, vec3(0.2126, 0.7152, 0.0722));     // luminance weight
        dirAccum += L * w;
        wSum += w;
    }

    outIrradiance = vec4(irr, 1.0);          // alpha = coverage
    outDirection  = vec4(dirAccum, wSum);    // rgb = sum(w * L), a = sum(w)
}