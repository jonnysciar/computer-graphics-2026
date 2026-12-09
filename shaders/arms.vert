#version 450
#extension GL_ARB_separate_shader_objects : enable

#define MAX_JOINTS 64 // = MAX_JOINTS in uniform_buffers.hpp

layout(binding = 0, set = 0) uniform SkinnedUniformBufferObject {
	mat4 mvpMat[MAX_JOINTS];
	mat4 mMat[MAX_JOINTS];
	mat4 nMat[MAX_JOINTS];
} ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inTangent;
layout(location = 4) in uvec4 inJointIndex;
layout(location = 5) in vec4 inJointWeight;

layout(location = 0) out vec2 fragUV;
layout(location = 1) out float fragDepth;

void main() {
    gl_Position = inJointWeight.x * 
				  ubo.mvpMat[inJointIndex.x] * vec4(inPosition, 1.0);
	
	gl_Position += inJointWeight.y * 
				  ubo.mvpMat[inJointIndex.y] * vec4(inPosition, 1.0);
	
	gl_Position += inJointWeight.z * 
				  ubo.mvpMat[inJointIndex.z] * vec4(inPosition, 1.0);
	gl_Position += inJointWeight.w * 
				  ubo.mvpMat[inJointIndex.w] * vec4(inPosition, 1.0);

	fragDepth = gl_Position.w;
	fragUV = inUV;
}