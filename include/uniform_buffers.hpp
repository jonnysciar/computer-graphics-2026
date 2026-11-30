#pragma once

#include <glm/glm.hpp>

#define NUM_LIGHTS 19

// The uniform buffer object used in this example
struct UniformBufferObject {
    alignas(16) glm::mat4 mvpMat;
    alignas(16) glm::mat4 mMat;
    alignas(16) glm::mat4 nMat;
    alignas(16) glm::vec4 lmRect;
    alignas(16) glm::vec4 lmBoxMin;
    alignas(16) glm::vec4 lmBoxSize;
};

struct GlobalUniformBufferObject {
    alignas(16) glm::vec4 lightColor[NUM_LIGHTS];
    alignas(16) glm::vec4 lightPos[NUM_LIGHTS];
    alignas(16) glm::vec4 lightParams[NUM_LIGHTS];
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
