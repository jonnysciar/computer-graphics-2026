#version 450
#extension GL_ARB_separate_shader_objects : enable
#extension GL_GOOGLE_include_directive : enable

// ------------------------------------------------------------
//  INPUT / OUTPUT
// ------------------------------------------------------------
layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNorm;
layout(location = 2) in vec2 fragUV;
layout(location = 3) in vec4 fragTan;
layout(location = 4) in vec2 fragLightUV;

layout(location = 0) out vec4 outColor;

// ------------------------------------------------------------
//  UNIFORMS
// ------------------------------------------------------------
#define NUM_LIGHTS 19        // = ShadowMapperParams::lightCount (light i <-> shadow layers 6i..6i+5)

layout(binding = 1, set = 0) uniform GlobalUniformBufferObject {
    vec4 lightColor[NUM_LIGHTS]; // rgb = colour of light i
    vec4 lightPos[NUM_LIGHTS]; // xyz = world position of light i
    vec4 lightParams[NUM_LIGHTS]; // x = on/off, y = g, z = beta, w = NEW: squared influence radius (0 = unbounded), computed on the CPU
    vec4 playerPos;
    vec4 settings; //x = enable shadows, y = shading technique, z = num of usable lights
} gubo;

// ------------------------------------------------------------
//  TEXTURE MAPS
// ------------------------------------------------------------
layout(binding = 2, set = 0) uniform sampler2D textureMap[5];
layout(binding = 3, set = 0) uniform sampler2DArrayShadow shadowMaps;
layout(binding = 4, set = 0) uniform sampler2D lightMap;
layout(binding = 5, set = 0) uniform sampler2D lightDirMap;

const float PI = 3.14159265359;

mat3 computeTBN(vec3 N, vec3 T, float tangentW) {
    N = normalize(N);
    T = normalize(T - dot(T, N) * N); // Gram-Schmidt re-orthogonalization
    vec3 B = cross(N, T) * tangentW; // w holds the handedness (+1 / -1)
    return mat3(T, B, N); // columns: tangent space -> world space
}

vec3 computeNormalMap(mat3 TBN) {
    vec3 n = texture(textureMap[1], fragUV).rgb * 2.0 - 1.0;
    return normalize(TBN * n);
}

vec3 computeF0(vec3 albedo, float metallic) {
    return mix(vec3(0.04), albedo, metallic);
}

// pow(x, 5) without the pow() (x already in [0,1])
float pow5(float x) {
    float x2 = x * x;
    return x2 * x2 * x;
}

#include "shadow_common.glsl"

// ------------------------------------------------------------
//  BRDFs. Everything that does not depend on L is precomputed once per fragment
// ------------------------------------------------------------
struct BrdfConst {
    // Cook-Torrance
    float a2; // alpha^2 of GGX
    float kG; // Schlick-GGX k
    float Gv; // geometry term for the view direction (loop-invariant)
    float specScale; // dielectric/metal specular scale
    // Blinn-Phong
    float shininess;
    float normFactor;
};

const float DIELECTRIC_SPEC_SCALE = 0.5;

BrdfConst precomputeBrdf(float metallic, float roughness, float NdotV) {
    BrdfConst c;
    float alpha = roughness * roughness;
    c.a2 = alpha * alpha;
    float k = roughness + 1.0;
    c.kG = (k * k) * 0.125;
    c.Gv = NdotV / (NdotV * (1.0 - c.kG) + c.kG);
    c.specScale = mix(DIELECTRIC_SPEC_SCALE, 1.0, metallic);

    float invR = 1.0 - roughness;
    c.shininess = mix(2.0, 128.0, invR * invR);
    c.normFactor = (c.shininess + 2.0) / (8.0 * PI);
    return c;
}

// Normalized Blinn-Phong
vec3 blinnPhong(vec3 albedo, float metallic, vec3 F0, vec3 N, vec3 V, vec3 L,
    float NdotL, BrdfConst c) {
    vec3 H = normalize(V + L);
    float NdotH = max(dot(N, H), 0.0);
    float VdotH = max(dot(V, H), 0.0);

    vec3 F = F0 + (1.0 - F0) * pow5(1.0 - VdotH);

    vec3 f_specular = F * (c.normFactor * pow(NdotH, c.shininess)) * NdotL * PI;
    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    return kD * albedo * NdotL + f_specular;
}

vec3 cookTorrance(vec3 albedo, float metallic, vec3 F0, vec3 N, vec3 V, vec3 L,
    float NdotL, float NdotV, BrdfConst c) {
    vec3 H = normalize(V + L);
    float NdotH = max(dot(N, H), 0.0);

    vec3 F = F0 + (1.0 - F0) * pow5(clamp(1.0 - max(dot(V, H), 0.0), 0.0, 1.0));

    float denom = max(NdotH * NdotH * (c.a2 - 1.0) + 1.0, 0.0001);
    float D = c.a2 / (PI * denom * denom);
    float G = c.Gv * (NdotL / (NdotL * (1.0 - c.kG) + c.kG));

    vec3 f_specular = (D * G * F) / max(4.0 * NdotV * NdotL, 0.0001) * NdotL * PI * c.specScale;
    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    return kD * albedo * NdotL + f_specular;
}

vec3 computeLight(vec3 albedo) {
    float metallic = texture(textureMap[2], fragUV).r;
    float roughness = clamp(texture(textureMap[3], fragUV).r, 0.04, 1.0);
    float ao = texture(textureMap[4], fragUV).r;

    mat3 TBN = computeTBN(fragNorm, fragTan.xyz, fragTan.w);
    vec3 N = normalize(computeNormalMap(TBN));   // detail normal (normal map)

    vec3 V = normalize(gubo.playerPos.xyz - fragPos);
    vec3 Ng = normalize(fragNorm);               // geometric normal: what the bake used
    float NdotV = max(dot(N, V), 0.0001);

    vec3 F0 = computeF0(albedo, metallic);

    const int mode = int(gubo.settings.y);
    BrdfConst brdf = precomputeBrdf(metallic, roughness, NdotV);

    // ---- baked data ----
    vec4 e4 = texture(lightMap, fragLightUV);      // rgb = irradiance, a = coverage
    vec4 d4 = texture(lightDirMap, fragLightUV);   // rgb = sum(w * L), a = sum(w)

    float cov = max(e4.a, 1e-3);                   // un-premultiply by coverage (fixes edge bleeding)
    vec3  E   = (e4.a > 0.01) ? e4.rgb / cov : vec3(0.05);   // small fallback if fully uncovered
    vec3  Dv  = d4.rgb / cov;
    float W   = d4.a   / cov;
    float len = length(Dv);

    // plain baked diffuse: used where there is no usable dominant direction
    vec3 flatDiffuse = E * albedo * (1.0 - metallic);
    vec3 direct = flatDiffuse;

    if (e4.a > 0.01 && len > 1e-4 && W > 1e-5) {
        vec3  Ld     = Dv / len;                          // dominant light direction
        float conf   = clamp(len / W, 0.0, 1.0);          // 1 = one dominant light, ~0 = lights cancel
        float NdotLg = max(dot(Ng, Ld), 0.1);
        float NdotL  = max(dot(N, Ld), 0.0);
        vec3  Lcol   = E / NdotLg;                        // radiance of the dominant light (shadow included)

        vec3 fr;
        if (mode == 1) fr = blinnPhong(albedo, metallic, F0, N, V, Ld, NdotL, brdf);
        else if (mode == 2) fr = cookTorrance(albedo, metallic, F0, N, V, Ld, NdotL, NdotV, brdf);
        else fr = albedo * NdotL;

        direct = mix(flatDiffuse, Lcol * fr, conf);
    }

    vec3 ambient = vec3(0.03) * albedo * ao;

    return direct * ao + ambient;
}

// ============================================================
//  MAIN
// ============================================================
void main() {
    vec4 base = texture(textureMap[0], fragUV); // sampled once instead of twice
    outColor = vec4(computeLight(base.rgb), base.a);
}
