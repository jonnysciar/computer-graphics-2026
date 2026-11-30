#pragma once

#include "modules/Starter.hpp"
#include "modules/Scene.hpp"
#include "ShadowMapper.hpp"
#include <glm/fwd.hpp>

class BaseProjectAccess : public BaseProject {
  private:
    static BaseProjectAccess *getPtr(BaseProject *bp) { return static_cast<BaseProjectAccess *>(bp); }

  public:
    static VkFormat findDepthFormatAccess(BaseProject *bp) { return getPtr(bp)->findDepthFormat(); }
    static VkCommandBuffer beginSingleTimeCommandsAccess(BaseProject *bp) {
        return getPtr(bp)->beginSingleTimeCommands();
    }
    static void endSingleTimeCommandsAccess(BaseProject *bp, VkCommandBuffer cmd) {
        getPtr(bp)->endSingleTimeCommands(cmd);
    }
    static std::vector<VkImage> &swapChainImagesAccess(BaseProject *bp) { return getPtr(bp)->swapChainImages; }
    static void waitIdleAccess(BaseProject *bp) { vkDeviceWaitIdle(getPtr(bp)->device); }
};

struct StaticPointLight {
    glm::vec4 position;
    glm::vec4 color; // rgb: color, a: g params
};

class StaticLightMapper {
  public:
    struct BakeUniforms {
        glm::vec4 params;
        StaticPointLight lights[128]; // 32-byte struct, alignas(16) from the vec3 is enough
    };

    struct LightmapInfo { // per-instance, std140-friendly
        glm::vec4 rect;   // atlas offset.xy, size.xy
        glm::vec4 boxMin;
        glm::vec4 boxSize;
    };

    struct BakePushConstants {
        glm::mat4 model;
        LightmapInfo lm;
    };

  private:
    BaseProject *bp = nullptr;
    uint32_t lmWidth = 512;
    uint32_t lmHeight = 512;

    RenderPass rp;
    DescriptorSetLayout dsl;
    DescriptorSet ds;
    Pipeline p;

    BakeUniforms lightData{};

  public:
    void updateBakeUniform(const std::vector<StaticPointLight> &lights, bool enableShadows) {
        lightData.params.x = static_cast<int32_t>(std::min<size_t>(lights.size(), 128));
        for (int i = 0; i < lightData.params.x; ++i) {
            lightData.lights[i] = lights[i];
        }
        lightData.params.y = enableShadows ? 1.0f : 0.0f;
    }

    // Call during setup (before pipelinesAndDescriptorSetsInit / descriptor pool creation)
    void initResources(BaseProject *bp, VertexDescriptor *bakeVD, const std::string &vertSpv,
                       const std::string &fragSpv, uint32_t width = 512, uint32_t height = 512) {
        this->bp = bp;
        lmWidth = width;
        lmHeight = height;

        std::vector<AttachmentProperties> props = {{COLOR_AT,
                                                    VK_FORMAT_R16G16B16A16_SFLOAT,
                                                    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                                                    VK_IMAGE_ASPECT_COLOR_BIT,
                                                    false,
                                                    false,
                                                    {.color = {.float32 = {0.0f, 0.0f, 0.0f, 0.0f}}},
                                                    VK_SAMPLE_COUNT_1_BIT,
                                                    VK_ATTACHMENT_LOAD_OP_CLEAR,
                                                    VK_ATTACHMENT_STORE_OP_STORE,
                                                    VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                                                    VK_ATTACHMENT_STORE_OP_DONT_CARE,
                                                    VK_IMAGE_LAYOUT_UNDEFINED,
                                                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},
                                                   {COLOR_AT,
                                                    VK_FORMAT_R16G16B16A16_SFLOAT,
                                                    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                                                    VK_IMAGE_ASPECT_COLOR_BIT,
                                                    false,
                                                    false,
                                                    {.color = {.float32 = {0.0f, 0.0f, 0.0f, 0.0f}}},
                                                    VK_SAMPLE_COUNT_1_BIT,
                                                    VK_ATTACHMENT_LOAD_OP_CLEAR,
                                                    VK_ATTACHMENT_STORE_OP_STORE,
                                                    VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                                                    VK_ATTACHMENT_STORE_OP_DONT_CARE,
                                                    VK_IMAGE_LAYOUT_UNDEFINED,
                                                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},
                                                   {DEPTH_AT,
                                                    BaseProjectAccess::findDepthFormatAccess(bp),
                                                    VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                                                    VK_IMAGE_ASPECT_DEPTH_BIT,
                                                    true,
                                                    false,
                                                    {.depthStencil = {1.0f, 0}},
                                                    VK_SAMPLE_COUNT_1_BIT,
                                                    VK_ATTACHMENT_LOAD_OP_CLEAR,
                                                    VK_ATTACHMENT_STORE_OP_DONT_CARE,
                                                    VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                                                    VK_ATTACHMENT_STORE_OP_DONT_CARE,
                                                    VK_IMAGE_LAYOUT_UNDEFINED,
                                                    VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                                                    VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL}};

        rp.init(this->bp, static_cast<int>(lmWidth), static_cast<int>(lmHeight), 1, &props,
                RenderPass::getStandardDependencies(ATDEP_SIMPLE), true);
        rp.create();

        dsl.init(this->bp,
                 {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(BakeUniforms), 1},
                  {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 1}});

        VkPushConstantRange pcRange{};
        pcRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        pcRange.offset = 0;
        pcRange.size = sizeof(BakePushConstants);

        p.init(this->bp, bakeVD, vertSpv, fragSpv, {&dsl}, {pcRange});
        p.setCullMode(VK_CULL_MODE_NONE);
    }

    // Resize-safe, called from pipelinesAndDescriptorSetsInit()
    void pipelinesAndDescriptorSetsInit(VkDescriptorImageInfo shadowInfo) {
        p.create(&rp);
        ds.init(this->bp, &dsl, {shadowInfo}); // linkSize 0 -> VaSs[0]
    }

    // Counterpart, called from pipelinesAndDescriptorSetsCleanup()
    void pipelinesAndDescriptorSetsCleanup() {
        ds.cleanup();
        p.cleanup();
    }

    // Called once from SceneLoader::cleanUp()
    void localCleanup() {
        p.destroy();   // shader modules
        dsl.cleanup(); // descriptor set layout
        rp.cleanup();
        rp.destroy();
    }

    void bake(Scene &scene, const std::vector<Instance *> &instances,
              const std::unordered_map<const Instance *, LightmapInfo> &lmInfo, ShadowMapper &sm,
              const std::vector<glm::vec4> &lightPos) {
        BaseProjectAccess::waitIdleAccess(bp); // nobody may be reading the lightmap

        for (size_t i = 0; i < BaseProjectAccess::swapChainImagesAccess(bp).size(); ++i)
            ds.map(static_cast<int>(i), &lightData, 0); // refreshes the lights every time

        sm.updateUniformBuffer(0, lightPos); // current Wm of every caster

        VkCommandBuffer cmd = BaseProjectAccess::beginSingleTimeCommandsAccess(bp);
        sm.populateCommandBuffer(cmd, 0);
        rp.begin(cmd, 0);
        p.bind(cmd);

        for (Instance *inst : instances) {
            if (!inst)
                continue;

            BakePushConstants pc{inst->Wm, lmInfo.at(inst)};
            vkCmdPushConstants(cmd, p.pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(pc), &pc);
            ds.bind(cmd, p, 0, 0);
            auto *m = scene.M[inst->Mid];
            m->bind(cmd);
            vkCmdDrawIndexed(cmd, static_cast<uint32_t>(m->indices.size()), 1, 0, 0, 0);
        }

        rp.end(cmd);
        BaseProjectAccess::endSingleTimeCommandsAccess(bp, cmd); // submits and waits
    }

    VkDescriptorImageInfo getLightmapDescriptorInfo() { return rp.attachments[0].getViewAndSampler(); }
    VkDescriptorImageInfo getLightDirDescriptorInfo() { return rp.attachments[1].getViewAndSampler(); }
};
