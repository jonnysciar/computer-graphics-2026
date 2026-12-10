#version 450
#extension GL_ARB_separate_shader_objects : enable

// = MAX_JOINTS in uniform_buffers.hpp
#define MAX_JOINTS 64

layout(binding = 0, set = 0) uniform SkinnedUniformBufferObject {
    mat4 mvpMat[MAX_JOINTS];
    mat4 mMat[MAX_JOINTS];
    mat4 nMat[MAX_JOINTS];
} ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec2 inUV;
layout(location = 3) in uvec4 inJoints;
layout(location = 4) in vec4 inWeights;

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragNorm;
layout(location = 2) out vec2 fragUV;

void main() {
    // skinning: each vertex follows the joints it is bound to, weighted
    vec4 p = vec4(inPosition, 1.0);

    gl_Position = inWeights.x * ubo.mvpMat[inJoints.x] * p + inWeights.y * ubo.mvpMat[inJoints.y] * p +
                  inWeights.z * ubo.mvpMat[inJoints.z] * p + inWeights.w * ubo.mvpMat[inJoints.w] * p;

    fragPos = (inWeights.x * ubo.mMat[inJoints.x] * p + inWeights.y * ubo.mMat[inJoints.y] * p +
               inWeights.z * ubo.mMat[inJoints.z] * p + inWeights.w * ubo.mMat[inJoints.w] * p).xyz;

    fragNorm = normalize(inWeights.x * mat3(ubo.nMat[inJoints.x]) * inNorm +
                         inWeights.y * mat3(ubo.nMat[inJoints.y]) * inNorm +
                         inWeights.z * mat3(ubo.nMat[inJoints.z]) * inNorm +
                         inWeights.w * mat3(ubo.nMat[inJoints.w]) * inNorm);
    fragUV = inUV;
}
