#pragma once

#include "AnimationController.hpp"
#include "CameraController.hpp"
#include "Hud/HudManager.hpp"
#include "InputManager.hpp"
#include "Scene/SceneLoader.hpp"
#include "Scene/SceneHandler.hpp"
#include "modules/Animations.hpp"
#include <memory>

class Game : public BaseProject {
  protected:
    std::unique_ptr<SceneLoader> sceneLoader;
    std::vector<std::unique_ptr<SceneHandler>> sceneHandlers;

    std::unique_ptr<HudManager> hudManager;
    std::unique_ptr<InputManager> inputManager;

    CameraController cameraController;
    GameStatus gameStatus;
    AnimBlender ab;
    SkeletalAnimation ska;

    // What to do when the window changes size
    void onWindowResize(int w, int h) override;

    // Here you load and setup all your Vulkan Models and Texutures.
    // Here you also create your Descriptor set layouts and load the shaders for the pipelines
    void localInit() override;

    // Here you create your pipelines and Descriptor Sets!
    void pipelinesAndDescriptorSetsInit() override;

    void updateUniformBuffer(uint32_t currentImage) override;

    void localCleanup() override;

    // Here you destroy your pipelines and Descriptor Sets!
    void pipelinesAndDescriptorSetsCleanup() override;

  public:
    static void populateCommandBufferAccess(VkCommandBuffer commandBuffer, int currentImage, void *params);

    // Here you set the main application parameters
    void setWindowParameters() override;
    virtual ~Game() = default;

  private:
    void populateCommandBuffer(VkCommandBuffer commandBuffer, int currentImage);
    float handleMovement();
};
