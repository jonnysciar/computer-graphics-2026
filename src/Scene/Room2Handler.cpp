#include "Scene/Room2Handler.hpp"
#include "Hud/HudManager.hpp"

#include "Scene/HandlerHelper.hpp"

#include <modules/Scene.hpp>

Room2Handler::Room2Handler(SceneLoader *sceneLoader, HudManager *hudManager, GameStatus &gs)
    : SceneHandler(sceneLoader, hudManager) {
    for (auto &torch : gs.torches) {
        if (torch.room != 2 || !torch.interactable)
            continue;
        interMap.insert(
            {torch.id, Interactable{.instance = nullptr, .callback = [this, &torch](Interactable &, GameStatus &gs) {
                                        if (gs.state != GameStatus::State::GAME)
                                            return;

                                        torch.on = !torch.on;
                                        setDoorOpen("door_1_4", HandlerHelper::isTorchPuzzleSatisfied(gs.torches), gs);
                                    }}});
    }

    // the torch puzzle lifts the secret door
    addDoor("door_1_4", &GameStatus::door_1_4, "door_lift");
    InstanceAnimation &lift = animations.at("door_1_4");
    lift.solidWhileMoving = true;
    lift.movingScale = glm::vec3(0.9f, 1.0f, 1.0f); // as thick as the wall it slides into

    setupInteractionController();
}

void Room2Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    auto torch = gs.torches | std::views::filter([id](auto &torch) { return torch.room == 2 && torch.id == id; });
    if (!torch.empty())
        hudManager->setPrompt(torch.front().on ? "Press E to extinguish" : "Press E to light");
}

void Room2Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->setPrompt("");
}

void Room2Handler::onEvent(GameStatus &gs, Key k) {
    switch (k.glfw_key) {
    case GLFW_KEY_E:
        interactionController->interact(gs);
        break;
    default:
        break;
    }
}
