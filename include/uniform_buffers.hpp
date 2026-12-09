#pragma once

#include <glm/glm.hpp>

#define NUM_LIGHTS 19

// Keep in sync with MAX_JOINTS in ghost.vert and arms.vert
#define MAX_JOINTS 64

// Arms and ghost: one set of matrices per joint, each already multiplied by the joint transform
struct SkinnedUniformBufferObject {
    alignas(16) glm::mat4 mvpMat[MAX_JOINTS];
    alignas(16) glm::mat4 mMat[MAX_JOINTS];
    alignas(16) glm::mat4 nMat[MAX_JOINTS];
};

struct UniformBufferObject {
    alignas(16) glm::mat4 mvpMat;
    alignas(16) glm::mat4 mMat;
    alignas(16) glm::mat4 nMat;
    alignas(16) glm::vec4 lmRect;
    alignas(16) glm::vec4 lmBoxMin;
    alignas(16) glm::vec4 lmBoxSize;
};

struct GlobalUniformBufferObject {
    alignas(16) glm::vec4 playerPos;
    alignas(16) glm::vec4 settings;
};

struct ShadowUBO {
    alignas(16) glm::mat4 model;  // caster world matrix
    alignas(16) glm::vec4 params; // x = near, y = far, z = light count
    alignas(16) glm::vec4 lightPos[NUM_LIGHTS];
};

struct LightUniformBufferObject {
    alignas(16) glm::vec4 lightColor; // rgb = colour of light i, a = on/off
    alignas(16) glm::vec4 playerPos;
};

struct Vertex {
    glm::vec3 pos;
    glm::vec3 norm;
    glm::vec2 UV;
    glm::vec4 tan;
};

struct SkinnedVertex {
    glm::vec3 pos;
    glm::vec3 norm;
    glm::vec2 UV;
    glm::uvec4 joints;
    glm::vec4 weights;
};

struct VertexArms {
    glm::vec3 pos;
    glm::vec3 norm;
    glm::vec2 UV;
    glm::vec4 tan;
    glm::uvec4 jointIndices;
    glm::vec4 weights;
};
