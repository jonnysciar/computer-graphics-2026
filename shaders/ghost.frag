#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNorm;
layout(location = 2) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

layout(binding = 1, set = 0) uniform LightUniformBufferObject {
    // rgb = emitted colour, a = opacity
    vec4 lightColor;
    vec4 playerPos;
} lubo;

// skin, dress, hair: the U of each part is shifted by UV_SHIFT * (part + 1)
layout(binding = 2, set = 0) uniform sampler2D textureMap[3];

const float UV_SHIFT = 10.0;

// nearest texel with repetition: the textures are pixel art of 32 to 64 texels
vec3 fetch(sampler2D tex, vec2 uv) {
    ivec2 size = textureSize(tex, 0);
    ivec2 p = clamp(ivec2((uv - floor(uv)) * vec2(size)), ivec2(0), size - 1);
    return texelFetch(tex, p, 0).rgb;
}

// Unlit like emissive.frag: the texture times the emitted colour, brighter on the silhouette
void main() {
    int part = int(floor((fragUV.x + 0.5) / UV_SHIFT)) - 1;
    vec2 uv = vec2(fragUV.x - UV_SHIFT * float(part + 1), fragUV.y);

    vec3 texColor = part == 0 ? fetch(textureMap[0], uv) : (part == 1 ? fetch(textureMap[1], uv) : fetch(textureMap[2], uv));

    vec3 N = normalize(fragNorm);
    vec3 V = normalize(lubo.playerPos.xyz - fragPos);
    float rim = 1.0 - abs(dot(N, V));

    vec3 color = lubo.lightColor.rgb * texColor + 0.35 * rim * rim * lubo.lightColor.rgb;
    outColor = vec4(color, lubo.lightColor.a);
}
