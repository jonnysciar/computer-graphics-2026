#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 0, set = 0) uniform UniformBufferObject {
    mat4 mvpMat;
    mat4 mMat;
    mat4 nMat;
    vec4 lmRect;
    vec4 lmBoxMin;
    vec4 lmBoxSize;
} ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inTangent;

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragNorm;
layout(location = 2) out vec2 fragUV;
layout(location = 3) out vec4 fragTan;
layout(location = 4) out vec2 fragLightUV;

// rect = (offset.xy, size.xy) of the instance's cell in the atlas, in [0,1]
// boxMin / boxSize = local-space AABB of the model
// planar > 0.5: one top-down chart on the whole cell (set by SceneLoader::buildLightmapLayout)
vec2 lightmapUV(vec3 pLocal, vec3 nLocal, vec4 rect, vec3 boxMin, vec3 boxSize, float planar) {
    if (planar > 0.5) {
        vec2 p = clamp((pLocal.xz - boxMin.xz) / max(boxSize.xz, vec2(1e-4)), 0.0, 1.0);
        return rect.xy + mix(vec2(0.03), vec2(0.97), p) * rect.zw;
    }

    vec3 an = abs(nLocal);
    int axis = (an.x > an.y && an.x > an.z) ? 0 : ((an.y > an.z) ? 1 : 2);
    float side = (nLocal[axis] >= 0.0) ? 0.0 : 1.0;

    vec3 t = clamp((pLocal - boxMin) / max(boxSize, vec3(1e-4)), 0.0, 1.0);
    vec2 c = (axis == 0) ? t.yz : ((axis == 1) ? t.xz : t.xy);

    c = mix(vec2(0.03), vec2(0.97), c);          // inset: avoids bleeding between charts
    vec2 cell = (vec2(float(axis), side) + c) / vec2(3.0, 2.0);   // 3x2 chart grid
    return rect.xy + cell * rect.zw;
}

void main() {
    gl_Position = ubo.mvpMat * vec4(inPosition, 1.0);
    fragPos = (ubo.mMat * vec4(inPosition, 1.0)).xyz;
    fragNorm = normalize((ubo.nMat * vec4(inNorm, 0.0)).xyz);
    fragUV = inUV;
    fragTan = vec4(normalize(mat3(ubo.mMat) * inTangent.xyz), inTangent.w);

    // in main(), delete worldPos/worldNormal/projected/fract and write:
    fragLightUV = lightmapUV(inPosition, inNorm, ubo.lmRect, ubo.lmBoxMin.xyz, ubo.lmBoxSize.xyz, ubo.lmBoxMin.w);
}
