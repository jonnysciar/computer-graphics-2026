#include "Scene/Room3Handler.hpp"
#include "Scene/HandlerHelper.hpp"
#include "Hud/HudManager.hpp"

#include <modules/Scene.hpp>

Room3Handler::Room3Handler(SceneLoader *sceneLoader, HudManager *hudManager) : SceneHandler(sceneLoader, hudManager) {
    interMap = {
        {"key_3", Interactable{.instance = nullptr,
                               .callback =
                                   [](Interactable &i, GameStatus &gs) {
                                       HandlerHelper::hideInstance(i.instance);
                                       gs.getPlayer().pickUp(*i.instance->id);
                                       gs.setLockDoor("door_7_o", false);
                                       return false;
                                   }}},
        {"door_2_3", Interactable{.instance = nullptr, .callback = [hudManager](Interactable &i, GameStatus &gs) {
                                      return HandlerHelper::doorCallback(i.instance, gs, hudManager);
                                  }}}};
    setupInteractionController();
}

void Room3Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    HandlerHelper::setPrompt(id, gs, hudManager);
}

void Room3Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->removePrompt();
}
