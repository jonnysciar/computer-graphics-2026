#version 450
#extension GL_ARB_separate_shader_objects : enable

#define MAX_JOINTS 64 // = MAX_JOINTS in uniform_buffers.hpp

layout(binding = 0, set = 0) uniform UniformBufferObject {
    mat4 mvpMat;
    mat4 mMat;
    mat4 nMat;
} ubo;

layout(binding = 3, set = 0) uniform SkinUniformBufferObject {
    mat4 bones[MAX_JOINTS];
} skin;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec2 inUV;
layout(location = 3) in uvec4 inJoints;
layout(location = 4) in vec4 inWeights;

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragNorm;
layout(location = 2) out vec2 fragUV;

void main() {
    // skinning: each vertex follows the bones it is bound to, weighted
    mat4 s = inWeights.x * skin.bones[inJoints.x] + inWeights.y * skin.bones[inJoints.y] +
             inWeights.z * skin.bones[inJoints.z] + inWeights.w * skin.bones[inJoints.w];
    vec4 p = s * vec4(inPosition, 1.0);

    gl_Position = ubo.mvpMat * p;
    fragPos = (ubo.mMat * p).xyz;
    fragNorm = normalize(mat3(ubo.nMat) * mat3(s) * inNorm);
    fragUV = inUV;
}
