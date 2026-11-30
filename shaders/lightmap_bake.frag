#version 450
#extension GL_GOOGLE_include_directive : enable

struct StaticPointLight {
    vec3 position;
    float beta;
    vec3 color;
    float g;
};

const int MAX_STATIC_LIGHTS = 128;

layout(set = 0, binding = 0) uniform BakeUniforms {
    int lightCount;
    int pad0, pad1, pad2;
    StaticPointLight lights[MAX_STATIC_LIGHTS];
} ubo;

layout(set = 0, binding = 1) uniform sampler2DArrayShadow shadowMaps;

layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNorm;

layout(location = 0) out vec4 outIrradiance;
layout(location = 1) out vec4 outDirection;

#include "shadow_common.glsl"

void main() {
    vec3 N = normalize(fragNorm);

    float shadowRes  = float(textureSize(shadowMaps, 0).x);
    float uvScale    = 0.5 * (1.0 - 2.0 * SHADOW_GUARD_TEXELS / shadowRes);
    int shadowLights = textureSize(shadowMaps, 0).z / 6;

    vec3 irr = vec3(0.0);
    vec3 dirAccum = vec3(0.0);
    float wSum = 0.0;

    for (int i = 0; i < ubo.lightCount; ++i) {
        vec3 lPos = ubo.lights[i].position;
        vec3 toLight = lPos - fragPos;
        float invD = inversesqrt(max(dot(toLight, toLight), 1e-8));
        vec3 L = toLight * invD;

        float NdotL = max(dot(N, L), 0.0);
        if (NdotL <= 0.0) continue;

        // same attenuation as the runtime formula
        vec3 c = ubo.lights[i].color * pow(ubo.lights[i].g * invD, 2.0) * NdotL;
        if (max(c.r, max(c.g, c.b)) < 1e-4) continue;

        // shadow lookup last, it is the expensive step
        float vis = 1.0;
        if (i < shadowLights) {
            vis = computeShadow(fragPos, i, lPos, N, L, NdotL, uvScale);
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