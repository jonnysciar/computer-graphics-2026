#include "Scene/SceneLoader.hpp"

#include "CameraController.hpp"
#include "GameStatus.hpp"
#include "Player.hpp"
#include "ShadowMapper.hpp"
#include "StaticLightBaker.hpp"
#include "modules/Animations.hpp"
#include "modules/Scene.hpp"
#include "uniform_buffers.hpp"

#include <glm/fwd.hpp>
#include <glm/gtx/string_cast.hpp>

#include <cstdlib>
#include <glm/geometric.hpp>
#include <iostream>
#include <ranges>
#include <unordered_set>
#include <utility>
#include <vector>
#include <vulkan/vulkan_core.h>

std::vector<PipelineAndTexturesDefs>
SceneLoader::generateTextureDef(std::string_view tech_name, std::vector<Pipeline> &pipelines, int numTextures) {
    std::vector<TextureDefs> textDefs;
    textDefs.reserve(numTextures + 2);

    for (int i = 0; i < numTextures; i++) {
        textDefs.emplace_back(true, i, VkDescriptorImageInfo{});
    }

    if (tech_name == "General") {
        textDefs.emplace_back(false, 0, VkDescriptorImageInfo{});
        textDefs.emplace_back(false, 0, VkDescriptorImageInfo{});
    }

    std::vector<PipelineAndTexturesDefs> pts;
    pts.reserve(pipelines.size());
    for (auto &pipeline : pipelines) {
        pts.emplace_back(&pipeline, std::vector<std::vector<TextureDefs>>{textDefs});
    }

    return pts;
}

void SceneLoader::generateVertexDescriptors(nlohmann::json &jsonFile) {
    for (auto &model : jsonFile.at("models")) {
        std::string vd_name = model.at("VD");

        if (vdMap.contains(vd_name))
            continue;

        VertexDescriptor vd{};
        if (vd_name == "VDSkinned") {
            vd.init(
                this->bp, {{0, sizeof(SkinnedVertex), VK_VERTEX_INPUT_RATE_VERTEX}},
                {{0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(SkinnedVertex, pos), sizeof(glm::vec3), POSITION},
                 {0, 1, VK_FORMAT_R32G32B32_SFLOAT, offsetof(SkinnedVertex, norm), sizeof(glm::vec3), NORMAL},
                 {0, 2, VK_FORMAT_R32G32_SFLOAT, offsetof(SkinnedVertex, UV), sizeof(glm::vec2), UV},
                 {0, 3, VK_FORMAT_R32G32B32A32_UINT, offsetof(SkinnedVertex, joints), sizeof(glm::uvec4), JOINTINDEX},
                 {0, 4, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(SkinnedVertex, weights), sizeof(glm::vec4),
                  JOINTWEIGHT}});
        } else if (vd_name == "VDArms") {
            vd.init(
                this->bp, {{0, sizeof(VertexArms), VK_VERTEX_INPUT_RATE_VERTEX}},
                {{0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexArms, pos), sizeof(glm::vec3), POSITION},
                 {0, 1, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexArms, norm), sizeof(glm::vec3), NORMAL},
                 {0, 2, VK_FORMAT_R32G32_SFLOAT, offsetof(VertexArms, UV), sizeof(glm::vec2), UV},
                 {0, 3, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(VertexArms, tan), sizeof(glm::vec4), TANGENT},
                 {0, 4, VK_FORMAT_R32G32B32A32_UINT, offsetof(VertexArms, jointIndices), sizeof(glm::uvec4),
                  JOINTINDEX},
                 {0, 5, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(VertexArms, weights), sizeof(glm::vec4), JOINTWEIGHT}});
        } else {
            vd.init(this->bp, {{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX}},
                    {{0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, pos), sizeof(glm::vec3), POSITION},
                     {0, 1, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, norm), sizeof(glm::vec3), NORMAL},
                     {0, 2, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, UV), sizeof(glm::vec2), UV},
                     {0, 3, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, tan), sizeof(glm::vec4), TANGENT}});
        }
        vdMap.insert({vd_name, std::move(vd)});
        VertexDescriptorRef vdr{};
        vdr.init(vd_name.c_str(), &vdMap.at(vd_name));
        vdrs.push_back(vdr);
    }
}

void SceneLoader::generateDescriptorSetLayout(nlohmann::json &technique, int numTextures) {
    std::string tech_name = technique.at("technique");

    if (dslMap.contains(tech_name))
        return;

    DescriptorSetLayout dsl{};
    if (tech_name == "General") {
        dsl.init(
            this->bp,
            {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(UniformBufferObject), 1},
             {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(GlobalUniformBufferObject), 1},
             {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, numTextures},
             {3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, numTextures, 1},
             {4, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, numTextures + 1, 1}});

    } else if (tech_name == "Ghost") {
        dsl.init(
            this->bp,
            {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(UniformBufferObject), 1},
             {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(LightUniformBufferObject), 1},
             {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, numTextures},
             {3, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(SkinUniformBufferObject), 1}});
    } else if (tech_name == "Emissive") {
        dsl.init(
            this->bp,
            {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(UniformBufferObject), 1},
             {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(LightUniformBufferObject), 1},
             {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, numTextures}});
    } else if (tech_name == "Arms") {
        dsl.init(
            this->bp,
            {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(ArmsUniformBufferObject), 1},
             {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(glm::vec4), 1},
             {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, numTextures}});
    } else {
        dsl.init(this->bp,
                 {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, sizeof(UniformBufferObject), 1},
                  {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0, numTextures}});
    }
    dslMap.insert({std::move(tech_name), std::move(dsl)});
}

void SceneLoader::generatePipelines(nlohmann::json &jsonFile, VkDevice dev, VkPhysicalDevice physicalDev) {
    for (auto &technique : jsonFile.at("instances")) {
        std::string tech_name = technique.at("technique");
        int numTextures = technique.at("elements")[0].at("texture").size();

        if (dslMap.contains(tech_name))
            continue;

        generateDescriptorSetLayout(technique, numTextures);

        std::string model_name = technique.at("elements")[0].at("model");
        std::string vd_name;

        for (const auto &model : jsonFile.at("models")) {
            if (model.at("id") == model_name) {
                vd_name = model.at("VD");
                break;
            }
        }

        if (vd_name.empty()) {
            std::cout << "ERROR FINDING VD\n";
            std::exit(EXIT_FAILURE);
        }

        auto &vd = vdMap.at(vd_name);

        std::vector<Pipeline> pipelines;
        for (auto &pipeline : technique.at("pipelines")) {
            std::string vert_shader = pipeline.at("vertex");
            std::string frag_shader = pipeline.at("fragment");
            Pipeline P{};
            P.init(this->bp, &vd, vert_shader, frag_shader, {&dslMap.at(tech_name)});
            if (tech_name != "General") {
                P.setCullMode(VK_CULL_MODE_NONE);
            }
            if (tech_name == "Emissive" || tech_name == "Ghost") {
                P.setTransparency(true);
            }

            pipelines.push_back(std::move(P));
        }

        pMap.insert({tech_name, std::move(pipelines)});
        TechniqueRef pr{};
        pr.init(tech_name.c_str(), generateTextureDef(tech_name, pMap.at(tech_name), numTextures), numTextures, &vd);
        prs.push_back(pr);
    }
}

void SceneLoader::generalUpdateUB(int currentImage, GameStatus &gameStatus, CameraController &cameraController) {
    UniformBufferObject ubo{};
    GlobalUniformBufferObject gubo{};

    gubo.playerPos = glm::vec4(gameStatus.getPlayer().pos, 1.0f);
    gubo.settings.x = gameStatus.getShading();

    // Each instance is drawn with its own world matrix (from scene.json), the same one used by its collider
    for (auto *instance : techInstMap["General"]) {
        ubo.mMat = instance->Wm;
        ubo.mvpMat = cameraController.viewPrjMat * ubo.mMat;
        ubo.nMat = glm::inverse(glm::transpose(ubo.mMat));

        ubo.lmRect = lmInfo.at(instance).rect;
        ubo.lmBoxMin = lmInfo.at(instance).boxMin;
        ubo.lmBoxSize = lmInfo.at(instance).boxSize;

        instance->DS[0][0]->map(currentImage, &ubo, 0);
        instance->DS[0][0]->map(currentImage, &gubo, 1);
    }
}

void SceneLoader::emissiveUpdateUB(int currentImage, GameStatus &gameStatus, CameraController &cameraController) {
    UniformBufferObject ubo{};
    LightUniformBufferObject lubo{};

    // Each instance is drawn with its own world matrix (from scene.json), the same one used by its collider
    for (auto *instance : techInstMap["Emissive"]) {
        ubo.mMat = instance->Wm;
        ubo.mvpMat = cameraController.viewPrjMat * ubo.mMat;
        ubo.nMat = glm::inverse(glm::transpose(ubo.mMat));

        instance->DS[0][0]->map(currentImage, &ubo, 0);

        auto t_opt = gameStatus.getTorch(*instance->id);

        lubo.lightColor = glm::vec4(1.0f, 0.2f, 0.0f, 1.0f);
        if (t_opt) {
            lubo.lightColor = glm::vec4(t_opt.value()->color, t_opt.value()->on ? 1.0f : 0.0f);
        }
        instance->DS[0][0]->map(currentImage, &lubo, 1);
    }
}

void SceneLoader::armsUpdateUB(int currentImage, GameStatus &gameStatus, CameraController &cameraController) {
    ArmsUniformBufferObject ubo{};
    auto &player = gameStatus.getPlayer();

    int num = player.TMsp ? player.TMsp->size() : sizeof(ubo.mMat) / sizeof(*ubo.mMat);
    glm::vec4 params{0.0f};
    params.x = -player.getOffset().z + 0.1f;
    for (auto *instance : techInstMap["Arms"]) {
        for (int i = 0; i < num; i++) {
            ubo.mMat[i] = cameraController.computeAttachedModelMat(player.pos, player.getOffset()) *
                          (player.TMsp ? player.TMsp->at(i) : glm::mat4(1.0f));
            ubo.mvpMat[i] = cameraController.viewPrjMat * ubo.mMat[i];
            ubo.nMat[i] = glm::inverse(glm::transpose(ubo.mMat[i]));
        }

        instance->DS[0][0]->map(currentImage, &ubo, 0);
        instance->DS[0][0]->map(currentImage, &params, 1);
    }
}

void SceneLoader::ghostUpdateUB(int currentImage, GameStatus &gameStatus, CameraController &cameraController) {
    UniformBufferObject ubo{};
    LightUniformBufferObject lubo{};
    SkinUniformBufferObject skin{};

    const Ghost *ghost = gameStatus.getGhost();
    lubo.lightColor = ghost ? glm::vec4(ghost->getEmission(), ghost->getAlpha()) : glm::vec4(1.0f);
    lubo.playerPos = glm::vec4(gameStatus.getPlayer().pos, 1.0f);
    for (int i = 0; i < MAX_JOINTS; i++) {
        skin.bones[i] = ghost ? ghost->getBones()[i] : glm::mat4(1.0f);
    }

    // the bones are written in every frame, also in the menus: the descriptor sets are recreated after a resize
    for (auto *instance : techInstMap["Ghost"]) {
        ubo.mMat = instance->Wm;
        ubo.mvpMat = cameraController.viewPrjMat * ubo.mMat;
        ubo.nMat = glm::inverse(glm::transpose(ubo.mMat));

        instance->DS[0][0]->map(currentImage, &ubo, 0);
        instance->DS[0][0]->map(currentImage, &lubo, 1);
        instance->DS[0][0]->map(currentImage, &skin, 3);
    }
}

void SceneLoader::computeRoomBounds() {
    for (const auto *inst : instances) {
        const std::string &id = *inst->id;
        if (!inst->C || !(id.starts_with("Wall_") || id.starts_with("Roof_")))
            continue;

        const int room = std::atoi(id.c_str() + 5); // "Wall_<room>_..." / "Roof_<room>"
        const AABBextents e = inst->C->getExtents();
        auto [it, isNew] = roomBounds.try_emplace(room, e);
        if (isNew)
            continue;

        auto &b = it->second;
        b.xMin = std::min(b.xMin, e.xMin);
        b.xMax = std::max(b.xMax, e.xMax);
        b.yMin = std::min(b.yMin, e.yMin);
        b.yMax = std::max(b.yMax, e.yMax);
        b.zMin = std::min(b.zMin, e.zMin);
        b.zMax = std::max(b.zMax, e.zMax);
    }
}

void SceneLoader::staticLightMapSubmitAccess(VkCommandBuffer cb, int img, void *p) {
    auto *self = static_cast<SceneLoader *>(p);
    std::vector<std::pair<ShadowMapper &, bool>> sms = {{self->shadowMapper, self->firstShadows},
                                                        {self->doorShadowMapper, self->renderShadows}};
    self->firstShadows = false;
    self->staticLightMapper.record(cb, img, self->scene, self->collectGeneralInstances(), self->lmInfo, sms,
                                   self->lightPos);
}

void SceneLoader::staticLightMapSubmitPlaceholder(VkCommandBuffer, int, void *) {}

SceneLoader::SceneLoader(BaseProject *bp, std::string_view scene_json, VkDevice dev, VkPhysicalDevice physicalDev,
                         int w, int h)
    : bp(bp), w(w), h(h) {
    std::ifstream ifs(scene_json.data());
    nlohmann::json jsonFile = nlohmann::json::parse(ifs);

    generateVertexDescriptors(jsonFile);
    generatePipelines(jsonFile, dev, physicalDev);

    int numElem = 0;
    std::unordered_set<std::string> unsolid;
    for (const auto &tech : jsonFile.at("instances")) {
        auto &elements = tech.at("elements");
        numElem += elements.size();
        for (const auto &elem : elements) {
            if (elem.contains("solid") && !elem.at("solid")) {
                unsolid.insert(elem.at("id"));
            }
        }
    }

    // TODO check
    this->bp->DPSZs.uniformBlocksInPool += numElem * 20;
    this->bp->DPSZs.texturesInPool += numElem * 20;
    this->bp->DPSZs.setsInPool += numElem * 10;

    int nPasses = pMap.begin()->second.size();
    if (scene.init(this->bp, nPasses, vdrs, prs, scene_json.data()) != 0) {
        std::cout << "ERROR LOADING THE SCENE\n";
        exit(-1);
    }
    animations.init(*scene.As[scene.AsIds.at("interactions")]);
    ghostAnims.init(*scene.As[scene.AsIds.at("ghost")]);
    armsAnims.init(*scene.As[scene.AsIds.at("arms")]);

    buildLightmapLayout();
    staticLightMapper.initResources(this->bp, &vdMap.at("VD"), "shaders/lightmap_bake.vert.spv",
                                    "shaders/lightmap_bake.frag.spv", 2048, 2048);

    ShadowMapperParams bp2;
    bp2.resolution = 256;
    shadowMapper.init(this->bp, &vdMap.at("VD"), dev, physicalDev, bp2);
    shadowMapper.attachScene(
        &scene, [](const Instance &in) { return !in.id->starts_with("flame") && !in.id->starts_with("door"); });
    doorShadowMapper.init(this->bp, &vdMap.at("VD"), dev, physicalDev, bp2);
    doorShadowMapper.attachScene(&scene, [](const Instance &in) { return in.id->starts_with("door"); });

    collisionDetector = std::make_unique<CollisionDetector>();
    for (int ti = 0; ti < scene.TechniqueInstanceCount; ti++) {
        for (int i = 0; i < scene.TI[ti].InstanceCount; i++) {
            auto *inst = &scene.TI[ti].I[i];
            instances.push_back(inst);
            techInstMap[*scene.TI[ti].T->id].push_back(inst);
            if (inst->C) {
                collisionDetector->addCollider(inst->C, !unsolid.contains(*inst->id));
            }
        }
    }

    computeRoomBounds();

    rp.init(this->bp);
    bp->submitCommandBuffer("bake", 0, staticLightMapSubmitPlaceholder, nullptr);
}

void SceneLoader::onResize(int newW, int newH) {
    // the colliders' wireframes are drawn in their own render pass: it must have the same size as the main one
    rp.width = newW;
    rp.height = newH;
    scene.ColShow.resizeScreen(newW, newH);
}

void SceneLoader::pipelinesAndDescriptorSetsInit() {
    rp.create();
    for (auto &ps : pMap | std::views::values) {
        for (auto &p : ps) {
            p.create(&rp);
        }
    }

    shadowMapper.pipelinesAndDescriptorSetsInit();
    doorShadowMapper.pipelinesAndDescriptorSetsInit();
    staticLightMapper.pipelinesAndDescriptorSetsInit(shadowMapper.getViewAndSampler(),
                                                     doorShadowMapper.getViewAndSampler());

    scene.TechniqueIds["General"]->PT[0].texDefs[0][5].info = staticLightMapper.getLightmapDescriptorInfo();
    scene.TechniqueIds["General"]->PT[0].texDefs[0][6].info = staticLightMapper.getLightDirDescriptorInfo();

    scene.pipelinesAndDescriptorSetsInit();
}

void SceneLoader::populateCommandBuffer(VkCommandBuffer commandBuffer, int currentImage) {
    rp.begin(commandBuffer, currentImage);
    for (int i = 0; i < pMap.begin()->second.size(); i++) {
        scene.populateCommandBuffer(commandBuffer, i, currentImage);
    }
    rp.end(commandBuffer);
}

void SceneLoader::updateUniformBuffer(int currentImage, GameStatus &gameStatus, CameraController &cameraController) {
    updateStaticLightMap(gameStatus);
    generalUpdateUB(currentImage, gameStatus, cameraController);
    emissiveUpdateUB(currentImage, gameStatus, cameraController);
    armsUpdateUB(currentImage, gameStatus, cameraController);
    ghostUpdateUB(currentImage, gameStatus, cameraController);

    // updates the view-projection matrix used to draw the colliders' wireframes
    scene.updateColliderVisualizer(currentImage, cameraController.viewPrjMat);
}

const std::vector<Instance *> &SceneLoader::getInstances() { return instances; }

CollisionDetector *SceneLoader::getCollisionDetector() const { return collisionDetector.get(); }

AnimTrack *SceneLoader::getAnimation(const std::string &name) {
    AnimTrack *track = animations.getAnim(name);
    if (track == nullptr)
        throw std::runtime_error("Animation not found: " + name);

    return track;
}

Animations *SceneLoader::getArmsAnimations() { return &armsAnims; }

Animations *SceneLoader::getGhostAnimations() { return scene.AsIds.contains("ghost") ? &ghostAnims : nullptr; }

const std::map<int, AABBextents> &SceneLoader::getRoomBounds() const { return roomBounds; }

void SceneLoader::refreshColliders() { scene.refreshColliderVisualizer(); }

void SceneLoader::cleanUp() {
    for (auto &dsl : dslMap | std::views::values) {
        dsl.cleanup();
    }

    for (auto &ps : pMap | std::views::values) {
        for (auto &p : ps) {
            p.destroy();
        }
    }

    shadowMapper.localCleanup();
    doorShadowMapper.localCleanup();
    staticLightMapper.localCleanup();

    animations.cleanup();
    ghostAnims.cleanup();
    armsAnims.cleanup();
    scene.localCleanup();
    rp.destroy();
}

void SceneLoader::pipelinesAndDescriptorSetsCleanup() {
    for (auto &ps : pMap | std::views::values) {
        for (auto &p : ps) {
            p.cleanup();
        }
    }

    staticLightMapper.pipelinesAndDescriptorSetsCleanup();
    shadowMapper.pipelinesAndDescriptorSetsCleanup();
    doorShadowMapper.pipelinesAndDescriptorSetsCleanup();

    scene.pipelinesAndDescriptorSetsCleanup();
    rp.cleanup();
}

void SceneLoader::setLights(GameStatus &gs) {
    const auto &torches = gs.getTorches();
    std::vector<StaticPointLight> lights;
    for (std::size_t k = 0; k < torches.size(); k++) {
        if (!torches[k].on)
            continue;
        // position.w = torch index, the same as in the shadow maps
        lights.push_back(StaticPointLight{.position = {torches[k].pos, static_cast<float>(k)},
                                          .color = {torches[k].color, torches[k].g}});
    }
    staticLightMapper.updateBakeUniform(lights, gs.isShadows());
}

void SceneLoader::updateStaticLightMap(GameStatus &gs) {
    if (gs.lightMapRunning) {
        // it was recorded and executed last frame: replace it with the no-op version
        bp->submitCommandBuffer("bake", 0, staticLightMapSubmitPlaceholder, nullptr);
        gs.lightMapRunning = false;
        return;
    }

    if (!gs.lightMapPending) {
        return;
    }

    auto instances = collectGeneralInstances();
    const auto &torches = gs.getTorches();
    this->lightPos.resize(torches.size());
    for (std::size_t k = 0; k < this->lightPos.size() && k < torches.size(); k++) {
        this->lightPos[k] = glm::vec4(torches[k].pos, 1.0f);
    }

    gs.lightMapPending = false;
    this->renderShadows = gs.shadowMapPending;
    setLights(gs);
    bp->submitCommandBuffer("bake", 0, staticLightMapSubmitAccess, this);
    gs.lightMapRunning = true;
    gs.shadowMapPending = false;
}

void SceneLoader::buildLightmapLayout() {
    std::vector<Instance *> generalInstances = collectGeneralInstances();
    const int g = static_cast<int>(std::ceil(std::sqrt(static_cast<float>(generalInstances.size()))));
    const float cell = 1.0f / g;

    for (size_t k = 0; k < generalInstances.size(); ++k) {
        Instance *inst = generalInstances[k];
        auto *m = scene.M[inst->Mid];

        const size_t stride = m->getVD()->Bindings[0].stride; // == sizeof(Vertex)
        const size_t count = m->vertices.size() / stride;

        glm::vec3 mn(FLT_MAX), mx(-FLT_MAX);
        for (size_t i = 0; i < count; ++i) {
            const auto *v = reinterpret_cast<const Vertex *>(m->vertices.data() + i * stride);
            mn = glm::min(mn, v->pos);
            mx = glm::max(mx, v->pos);
        }

        // Planar: every triangle faces up and none overlap in XZ, so a single top-down chart fits the whole mesh
        auto posAt = [&](uint32_t i) { return reinterpret_cast<const Vertex *>(m->vertices.data() + i * stride)->pos; };
        bool planar = m->indices.size() >= 3;
        float areaXZ = 0.0f;
        for (size_t t = 0; planar && t + 2 < m->indices.size(); t += 3) {
            const glm::vec3 a = posAt(m->indices[t]);
            const glm::vec3 n = glm::cross(posAt(m->indices[t + 1]) - a, posAt(m->indices[t + 2]) - a);
            planar = n.y > 0.5f * glm::length(n); // within 60° of up: rounding makes vertical walls slightly positive
            areaXZ += 0.5f * n.y;
        }
        planar = planar && areaXZ <= 1.001f * (mx.x - mn.x) * (mx.z - mn.z);

        lmInfo[inst] = {glm::vec4((k % g) * cell, (static_cast<float>(k) / g) * cell, cell, cell),
                        glm::vec4(mn, planar ? 1.0f : 0.0f), glm::vec4(mx - mn, 0.0f)};
    }
}

std::vector<Instance *> SceneLoader::collectGeneralInstances() {
    std::vector<Instance *> generalInstances;

    for (int k = 0; k < scene.TechniqueInstanceCount; k++) {
        const TechniqueInstances &ti = scene.TI[k];
        std::string techName = (ti.T && ti.T->id) ? *ti.T->id : "";

        if (techName != "General")
            continue;

        generalInstances.reserve(ti.InstanceCount);
        for (int j = 0; j < ti.InstanceCount; j++) {
            Instance &inst = ti.I[j];
            std::string instId = inst.id ? *inst.id : "";

            if (inst.Mid >= 0 && inst.Mid < scene.ModelCount && scene.M[inst.Mid] != nullptr) {
                generalInstances.push_back(&inst);
            }
        }
    }

    return generalInstances;
}
