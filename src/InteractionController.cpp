#include "InteractionController.hpp"

#include "Scene/SceneHandler.hpp"

#include <modules/Scene.hpp>

InteractionController::InteractionController(CollisionDetector *collisionDetector,
                                             std::vector<Interactable> interactables)
    : collisionDetector(collisionDetector), interactables(std::move(interactables)) {}

void InteractionController::checkInteractionReach(SceneHandler *handler, GameStatus &gs) {
    for (auto &interactable : interactables) {
        auto isCol = gs.getPlayer().reachCollider.collidesWith(*interactable.instance->C);
        if (isCol && !interactable.reachable) {
            handler->onInteractionReach(*interactable.instance->id, gs);
            interactable.reachable = true;
        } else if (!isCol && interactable.reachable) {
            handler->offInteractionReach(*interactable.instance->id, gs);
            interactable.reachable = false;
        }
    }
}

void InteractionController::interact(SceneHandler *handler, GameStatus &gs) {
    for (auto &in : interactables) {
        if (!in.reachable)
            continue;

        if (in.callback(in, gs)) {
            handler->onInteractionReach(*in.instance->id, gs);
        }
    }
}
