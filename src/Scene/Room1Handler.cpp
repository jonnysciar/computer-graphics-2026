#include "Scene/Room1Handler.hpp"
#include "Scene/HandlerHelper.hpp"
#include "Hud/HudManager.hpp"

Room1Handler::Room1Handler(SceneLoader *sceneLoader, HudManager *hudManager, GameStatus &gs)
    : SceneHandler(sceneLoader, hudManager) {
    interMap = {
        {"key_1", Interactable{.instance = nullptr,
                               .callback =
                                   [](Interactable &i, GameStatus &gs) {
                                       HandlerHelper::hideInstance(i.instance);
                                       gs.player.pickUp(*i.instance->id);
                                   }}},
        {"door_1_2", Interactable{.instance = nullptr,
                                  .callback = [this](Interactable &, GameStatus &gs) { toggleDoor("door_1_2", gs); }}},
        {"door_1_5", Interactable{.instance = nullptr,
                                  .callback = [this](Interactable &, GameStatus &gs) { toggleDoor("door_1_5", gs); }}}};
    addDoor("door_1_2", &GameStatus::door_1_2, "door_open_reverse");
    addDoor("door_1_5", &GameStatus::door_1_5, "door_open");

    for (auto &torch : gs.torches) {
        if (torch.room != 1 || !torch.interactable)
            continue;
        interMap.insert({torch.id, Interactable{.instance = nullptr,
                                                .callback = [this, &torch](Interactable &inter, GameStatus &gs) {
                                                    torch.on = !torch.on;
                                                    onInteractionReach(*inter.instance->id, gs);
                                                }}});
    }
    setupInteractionController();
}

void Room1Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    auto torch = gs.torches | std::views::filter([id](auto &torch) { return torch.room == 1 && torch.id == id; });
    if (!torch.empty()) {
        hudManager->setPrompt(torch.front().on ? "Press E to extinguish" : "Press E to light");
        return;
    }
    if (id == "door_1_2" || id == "door_1_5") {
        hudManager->setPrompt("Press E to open/close");
        return;
    }
    hudManager->setPrompt("Press E to pick up");
}

void Room1Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->setPrompt("");
}

void Room1Handler::onEvent(GameStatus &gs, Key k) {
    switch (k.glfw_key) {
    case GLFW_KEY_E:
        interactionController->interact(gs);
        sceneLoader->refreshColliders();
        break;
    default:
        break;
    }
}
