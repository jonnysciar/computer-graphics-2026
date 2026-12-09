#pragma once

#include <modules/Starter.hpp>
#include <modules/Scene.hpp>
#include <modules/Animations.hpp>

#include "CameraController.hpp"
#include "GameStatus.hpp"
#include "CollisionDetector.hpp"
#include "ShadowMapper.hpp"
#include "StaticLightBaker.hpp"

class SceneLoader {
  private:
    BaseProject *bp;
    int w, h;

    RenderPass rp{};

    std::map<std::string, DescriptorSetLayout> dslMap;
    std::map<std::string, VertexDescriptor> vdMap;
    std::map<std::string, std::vector<Pipeline>> pMap;

    Scene scene;
    Animations animations;
    Animations armsAnims;
    Animations ghostAnims;

    std::vector<VertexDescriptorRef> vdrs;
    std::vector<TechniqueRef> prs;
    std::vector<Instance *> instances;
    std::map<std::string, std::vector<Instance *>> techInstMap;

    std::unique_ptr<CollisionDetector> collisionDetector;

    StaticLightMapper staticLightMapper;
    ShadowMapper shadowMapper;
    ShadowMapper doorShadowMapper;
    std::unordered_map<const Instance *, StaticLightMapper::LightmapInfo> lmInfo;
    std::vector<glm::vec4> lightPos;
    bool renderShadows;
    bool firstShadows{true};

    // world matrix and bounds of each instance at the last check, to detect the objects that moved
    std::vector<glm::mat4> lastWm;
    std::vector<AABBextents> lastBox;

    // footprint of each room, from the colliders of its walls and roof
    std::map<int, AABBextents> roomBounds;

    static std::vector<PipelineAndTexturesDefs> generateTextureDef(std::string_view tech_name,
                                                                   std::vector<Pipeline> &pipelines, int numTextures);

    void generateVertexDescriptors(nlohmann::json &jsonFile);
    void generateDescriptorSetLayout(nlohmann::json &technique, int numTextures);
    void generatePipelines(nlohmann::json &jsonFile, VkDevice dev, VkPhysicalDevice physicalDev);

    void generalUpdateUB(int currentImage, GameStatus &gameStatus, CameraController &cameraController);
    void emissiveUpdateUB(int currentImage, GameStatus &gameStatus, CameraController &cameraController);
    void armsUpdateUB(int currentImage, GameStatus &gameStatus, CameraController &cameraController);
    void ghostUpdateUB(int currentImage, GameStatus &gameStatus, CameraController &cameraController);
    // joints: transform of each joint from SkeletalAnimation, nullptr for the rest pose
    static void fillSkinnedUB(SkinnedUniformBufferObject &ubo, const glm::mat4 &model, const glm::mat4 *joints,
                              std::size_t count, const glm::mat4 &viewPrj);

    void computeRoomBounds();

  public:
    static void staticLightMapSubmitAccess(VkCommandBuffer cb, int img, void *p);
    static void staticLightMapSubmitPlaceholder(VkCommandBuffer, int, void *);

    SceneLoader(BaseProject *bp, std::string_view scene_json, VkDevice dev, VkPhysicalDevice physicalDev, int w, int h);

    void onResize(int newW, int newH);

    void pipelinesAndDescriptorSetsInit();

    void populateCommandBuffer(VkCommandBuffer commandBuffer, int currentImage);

    void updateUniformBuffer(int currentImage, GameStatus &gameStatus, CameraController &cameraController);

    const std::vector<Instance *> &getInstances();

    CollisionDetector *getCollisionDetector() const;

    AnimTrack *getAnimation(const std::string &name);

    Animations *getArmsAnimations();

    // nullptr if scene.json has no "ghost" asset file
    Animations *getGhostAnimations();

    const std::map<int, AABBextents> &getRoomBounds() const;

    void refreshColliders();

    void cleanUp();

    void pipelinesAndDescriptorSetsCleanup();

    void setLights(GameStatus &gs);

    void updateStaticLightMap(GameStatus &gs);

    void buildLightmapLayout();

    std::vector<Instance *> collectGeneralInstances();

    void rebakeIfRequested(GameStatus &gs, float dt);
};
