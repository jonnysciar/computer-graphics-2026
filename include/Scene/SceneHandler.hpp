#pragma once

#include "CollisionDetector.hpp"
#include "InputManager.hpp"
#include "SceneLoader.hpp"
#include "InteractionController.hpp"
#include "Listener/Listener.hpp"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

struct Instance;
class HudManager;

class SceneHandler : public Listener<GameStatus &, Key>, Listener<GameStatus &, MouseState> {
  protected:
    using InteractableMap = std::map<std::string_view, Interactable>;
    InteractableMap interMap;
    SceneLoader *sceneLoader;
    HudManager *hudManager;
    std::vector<Instance *> instances;
    CollisionDetector *collisionDetector;
    std::unique_ptr<InteractionController> interactionController;

    void setupInteractionController() {
        std::vector<Interactable> interactables;
        interactables.reserve(interMap.size());
        for (const auto &instance : instances) {
            auto it = interMap.find(*instance->id);
            if (it == interMap.end())
                continue;

            auto inter = it->second;
            inter.instance = instance;
            interactables.push_back(std::move(inter));
        }

        interactionController = std::make_unique<InteractionController>(collisionDetector, std::move(interactables));
    }

  public:
    SceneHandler(SceneLoader *sceneLoader, HudManager *hudManager)
        : sceneLoader(sceneLoader), hudManager(hudManager), instances(this->sceneLoader->getInstances()),
          collisionDetector(this->sceneLoader->getCollisionDetector()) {}
    ~SceneHandler() override = default;

    virtual void onInteractionReach(std::string_view id, GameStatus &gs) = 0;
    virtual void offInteractionReach(std::string_view id, GameStatus &gs) = 0;

    void checkInteractionReach(GameStatus &gs) {
        if (!interactionController)
            return;

        interactionController->checkInteractionReach(this, gs);
    }

    void onEvent(GameStatus &gs, Key event) override {
        switch (event.glfw_key) {
        case GLFW_KEY_E:
            interactionController->interact(this, gs);
            sceneLoader->refreshColliders();
            break;
        default:
            break;
        }
    }

    void onEvent(GameStatus &gs, MouseState event) override {}
};
