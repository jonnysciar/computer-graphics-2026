#include "Scene/Room2Handler.hpp"
#include "Hud/HudManager.hpp"

#include "InteractionController.hpp"
#include "Scene/HandlerHelper.hpp"

#include <algorithm>
#include <modules/Scene.hpp>

Room2Handler::Room2Handler(SceneLoader *sceneLoader, HudManager *hudManager, GameStatus &gs)
    : SceneHandler(sceneLoader, hudManager) {
    for (const auto &torch : gs.getTorches()) {
        if (torch.room != 2 || !torch.interactable)
            continue;
        interMap.insert({torch.id, Interactable{.instance = nullptr, .callback = [](Interactable &i, GameStatus &gs) {
                                                    gs.toggleLight(*i.instance->id);

                                                    if (HandlerHelper::isTorchPuzzleSatisfied(gs.getTorches())) {
                                                        gs.setLockDoor("door_1_4", false);
                                                        gs.toggleDoor("door_1_4");
                                                    } else {
                                                        gs.toggleDoor("door_1_4");
                                                        gs.setLockDoor("door_1_4", true);
                                                    }
                                                    return true;
                                                }}});
    }

    setupInteractionController();
}

void Room2Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    HandlerHelper::setPrompt(id, gs, hudManager);
}

void Room2Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->removePrompt();
}
