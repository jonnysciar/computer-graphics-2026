#pragma once

#include "CollisionDetector.hpp"
#include "InputManager.hpp"
#include "InstanceAnimation.hpp"
#include "InteractionController.hpp"
#include "Listener/Listener.hpp"
#include "SceneLoader.hpp"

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
    std::map<std::string, InstanceAnimation> animations;
    std::map<std::string, Door GameStatus::*> doors;

    // The instance must be solid
    void addAnimation(const std::string &id, const std::string &animation) {
        auto it = std::ranges::find_if(instances, [&id](const Instance *instance) { return *instance->id == id; });
        if (it == instances.end())
            throw std::runtime_error("Animated instance not found: " + id);

        animations.try_emplace(id, *it, sceneLoader->getAnimation(animation));
    }

    void addDoor(const std::string &id, Door GameStatus::*door, const std::string &animation) {
        addAnimation(id, animation);
        doors[id] = door;
    }

    void setDoorOpen(const std::string &id, bool open, GameStatus &gs) {
        InstanceAnimation &animation = animations.at(id);
        if (animation.isOpening() == open)
            return;

        animation.toggle();
        if (open)
            (gs.*doors.at(id)).setIsOpen(true);
    }

    void toggleDoor(const std::string &id, GameStatus &gs) {
        if (gs.state != GameStatus::State::GAME || (gs.*doors.at(id)).getIsLocked())
            return;

        setDoorOpen(id, !animations.at(id).isOpening(), gs);
    }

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

    void updateAnimations(GameStatus &gs, float dt) {
        for (auto &[id, animation] : animations) {
            Collider *collider = animation.getInstance()->C;

            if (animation.isMoving() && !animation.solidWhileMoving && !animation.passable) {
                animation.passable = true;
                collisionDetector->addCollider(collider, false);
            }
            if (animation.update(dt)) {
                // the light goes through a door until it is fully closed
                if (auto door = doors.find(id); door != doors.end())
                    (gs.*door->second).setIsOpen(animation.isOpening());
            }

            // does not trap the player it comes down on
            if (animation.isMoving() && animation.solidWhileMoving && !animation.passable) {
                gs.player.updateColliders();
                if (gs.player.bodyCollider.collidesWith(*collider)) {
                    animation.passable = true;
                    collisionDetector->addCollider(collider, false);
                }
            }

            // solid again only when it does not trap the player
            if (animation.passable && !animation.isMoving()) {
                gs.player.updateColliders();
                if (!gs.player.bodyCollider.collidesWith(*collider)) {
                    animation.passable = false;
                    collisionDetector->addCollider(collider, true);
                }
            }
        }
    }

    void onEvent(GameStatus &gs, Key event) override {}
    void onEvent(GameStatus &gs, MouseState event) override {}
};
