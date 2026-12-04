// This has been adapted from the Vulkan tutorial

#include "Game.hpp"

#include "AnimationController.hpp"
#include "CameraController.hpp"
#include "GameStatus.hpp"
#include "Scene/Room1Handler.hpp"
#include "Scene/Room2Handler.hpp"
#include "Scene/Room3Handler.hpp"
#include "Scene/Room4Handler.hpp"
#include "Scene/Room5Handler.hpp"
#include "Scene/Room6Handler.hpp"
#include "Scene/Room7Handler.hpp"
#include "modules/Animations.hpp"
#include <algorithm>
#include <memory>

// What to do when the window changes size
void Game::onWindowResize(int w, int h) {
    std::cout << "Window resized to: " << w << " x " << h << "\n";

    sceneLoader->onResize(w, h);
    hudManager->onResize(w, h);
    inputManager->onResize(w, h);

    cameraController.onResize(w, h);
}

// Here you load and setup all your Vulkan Models and Texutures.
// Here you also create your Descriptor set layouts and load the shaders for the pipelines
void Game::localInit() {
    sceneLoader = std::make_unique<SceneLoader>(this, "assets/models/scene.json", device, physicalDevice, windowWidth,
                                                windowHeight);
    submitCommandBuffer("main", 1, populateCommandBufferAccess, this);

    hudManager = std::make_unique<HudManager>(this, windowWidth, windowHeight);

    gameStatus.getPlayer().setAnimations(sceneLoader->getArmsAnimations());

    gameStatus.loadLights("assets/models/lights.json");
    gameStatus.loadDoors("assets/models/doors.json", sceneLoader.get());
    gameStatus.loadGhost(sceneLoader.get());
    sceneLoader->setLights(gameStatus);

    sceneHandlers.push_back(std::make_unique<Room1Handler>(sceneLoader.get(), hudManager.get(), gameStatus));
    sceneHandlers.push_back(std::make_unique<Room2Handler>(sceneLoader.get(), hudManager.get(), gameStatus));
    sceneHandlers.push_back(std::make_unique<Room3Handler>(sceneLoader.get(), hudManager.get()));
    sceneHandlers.push_back(std::make_unique<Room4Handler>(sceneLoader.get(), hudManager.get()));
    sceneHandlers.push_back(std::make_unique<Room5Handler>(sceneLoader.get(), hudManager.get()));
    sceneHandlers.push_back(std::make_unique<Room6Handler>(sceneLoader.get(), hudManager.get(), gameStatus));
    sceneHandlers.push_back(std::make_unique<Room7Handler>(sceneLoader.get(), hudManager.get(), gameStatus));

    inputManager = std::make_unique<InputManager>(window, windowWidth, windowHeight);
    inputManager->Listenable<Key>::addListener(gameStatus.getPlayer().getPtr());
    inputManager->Listenable<Key>::addListener(gameStatus.getPtr());
    std::ranges::for_each(sceneHandlers, [&](auto &handler) {
        inputManager->Listenable<GameStatus &, Key>::addListener(handler->Listener<GameStatus &, Key>::getPtr());
    });

    hudManager->subscribeElements(*inputManager);
}

// Here you create your pipelines and Descriptor Sets!
void Game::pipelinesAndDescriptorSetsInit() {
    sceneLoader->pipelinesAndDescriptorSetsInit();
    hudManager->pipelinesAndDescriptorSetsInit();
}

// Here is where you update the uniforms.
void Game::updateUniformBuffer(uint32_t currentImage) {
    float deltaT = handleMovement();

    inputManager->update(gameStatus, deltaT);

    gameStatus.updateAnimations(deltaT);

    if (gameStatus.getState() == GameStatus::State::GAME) {
        std::ranges::for_each(sceneHandlers, [&](auto &handler) { handler->checkInteractionReach(gameStatus); });
    }

    sceneLoader->updateUniformBuffer(currentImage, gameStatus, cameraController);
    hudManager->updateUniformBuffer(currentImage, gameStatus, deltaT);
}

void Game::localCleanup() {
    sceneLoader->cleanUp();
    hudManager->cleanUp();
}

void Game::pipelinesAndDescriptorSetsCleanup() {
    sceneLoader->pipelinesAndDescriptorSetsCleanup();
    hudManager->pipelinesAndDescriptorSetsCleanup();
}

void Game::populateCommandBufferAccess(VkCommandBuffer commandBuffer, int currentImage, void *params) {
    auto *game = static_cast<Game *>(params);
    game->populateCommandBuffer(commandBuffer, currentImage);
}

void Game::setWindowParameters() {
    // window size, titile and initial background
    windowWidth = 800;
    windowHeight = 600;
    windowTitle = "The Haunted Castle";
    windowResizable = GLFW_TRUE;
}

void Game::populateCommandBuffer(VkCommandBuffer commandBuffer, int currentImage) {
    sceneLoader->populateCommandBuffer(commandBuffer, currentImage);
}

float Game::handleMovement() {
    float deltaT;
    auto m = glm::vec3(0.0f);
    auto r = glm::vec3(0.0f);
    bool fire = false;
    auto &player = gameStatus.getPlayer();
    getSixAxis(deltaT, m, r, fire);

    if (gameStatus.getState() == GameStatus::State::GAME) {
        glm::vec3 newPos = cameraController.computePos(player.pos, m, r, deltaT);
        player.pos = sceneLoader->getCollisionDetector()->resolveCollision(player, newPos);
        player.update(deltaT);
    }
    cameraController.updateViewPrjMat(player.pos);

    return deltaT;
}
