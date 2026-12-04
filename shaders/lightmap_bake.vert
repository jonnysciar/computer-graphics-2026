#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inTangent;

layout(push_constant) uniform BakePC {
    mat4 model;
    vec4 lmRect;
    vec4 lmBoxMin;
    vec4 lmBoxSize;
} pc;

layout(location = 0) out vec3 outFragPos;
layout(location = 1) out vec3 outFragNorm;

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
    vec4 worldPos = pc.model * vec4(inPosition, 1.0);
    outFragPos = worldPos.xyz;
    outFragNorm = normalize(mat3(pc.model) * inNorm);   // (use the normal matrix if you have non-uniform scale)

    vec2 uv = lightmapUV(inPosition, inNorm, pc.lmRect, pc.lmBoxMin.xyz, pc.lmBoxSize.xyz, pc.lmBoxMin.w);
    gl_Position = vec4(uv * 2.0 - 1.0, 0.5, 1.0);          // no Y flip, as discussed
}
