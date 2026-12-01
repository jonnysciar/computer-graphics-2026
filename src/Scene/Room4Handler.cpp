#include "Scene/Room4Handler.hpp"
#include "Scene/HandlerHelper.hpp"
#include "Hud/HudManager.hpp"

#include <modules/Scene.hpp>

Room4Handler::Room4Handler(SceneLoader *sceneLoader, HudManager *hudManager) : SceneHandler(sceneLoader, hudManager) {
    interMap = {{"key_2", Interactable{.instance = nullptr, .callback = [](Interactable &i, GameStatus &gs) {
                                           HandlerHelper::hideInstance(i.instance);
                                           gs.getPlayer().pickUp(*i.instance->id);
                                           gs.setLockDoor("door_2_3", false);
                                           return false;
                                       }}}};
    setupInteractionController();
}

void Room4Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    HandlerHelper::setPrompt(id, gs, hudManager);
}

void Room4Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->removePrompt();
}
