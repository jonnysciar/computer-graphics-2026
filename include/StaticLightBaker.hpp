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
};

struct StaticPointLight {
    glm::vec4 position;
    // rgb: color, a: g params
    glm::vec4 color;
};

class StaticLightMapper {
  public:
    struct BakeUniforms {
        glm::vec4 params;
        // 32-byte struct, the same layout as in lightmap_bake.frag
        StaticPointLight lights[128];
    };

    // per-instance, std140-friendly
    struct LightmapInfo {
        // atlas offset.xy, size.xy
        glm::vec4 rect;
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
                  {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 1},
                  {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 1, 1}});

        VkPushConstantRange pcRange{};
        pcRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        pcRange.offset = 0;
        pcRange.size = sizeof(BakePushConstants);

        p.init(this->bp, bakeVD, vertSpv, fragSpv, {&dsl}, {pcRange});
        p.setCullMode(VK_CULL_MODE_NONE);
    }

    // Resize-safe, called from pipelinesAndDescriptorSetsInit()
    void pipelinesAndDescriptorSetsInit(VkDescriptorImageInfo shadowInfo, VkDescriptorImageInfo doorShadowInfo) {
        p.create(&rp);
        // Bindings 1 and 2: static and door shadow maps
        ds.init(this->bp, &dsl, {shadowInfo, doorShadowInfo});
    }

    // Counterpart, called from pipelinesAndDescriptorSetsCleanup()
    void pipelinesAndDescriptorSetsCleanup() {
        ds.cleanup();
        p.cleanup();
    }

    // Called once from SceneLoader::cleanUp()
    void localCleanup() {
        // shader modules
        p.destroy();
        // descriptor set layout
        dsl.cleanup();
        rp.cleanup();
        rp.destroy();
    }

    void record(VkCommandBuffer cmd, int img, Scene &scene, const std::vector<Instance *> &instances,
                const std::unordered_map<const Instance *, LightmapInfo> &lmInfo,
                std::vector<std::pair<ShadowMapper &, bool>> &sms, const std::vector<glm::vec4> &lightPos) {
        // Per-image UBOs: this image's previous use has already finished (drawFrame waits its fence)
        ds.map(img, &lightData, 0);
        for (auto &[sm, renderShadows] : sms) {
            if (renderShadows) {
                sm.updateUniformBuffer(img, lightPos);
                sm.populateCommandBuffer(cmd, img);
            }
        }

        // the baker's render pass has a single framebuffer
        rp.begin(cmd, 0);
        p.bind(cmd);
        for (Instance *inst : instances) {
            BakePushConstants pc{inst->Wm, lmInfo.at(inst)};
            vkCmdPushConstants(cmd, p.pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(pc), &pc);
            ds.bind(cmd, p, 0, img);
            auto *m = scene.M[inst->Mid];
            m->bind(cmd);
            vkCmdDrawIndexed(cmd, static_cast<uint32_t>(m->indices.size()), 1, 0, 0, 0);
        }
        rp.end(cmd);
    }

    VkDescriptorImageInfo getLightmapDescriptorInfo() { return rp.attachments[0].getViewAndSampler(); }
    VkDescriptorImageInfo getLightDirDescriptorInfo() { return rp.attachments[1].getViewAndSampler(); }
};
