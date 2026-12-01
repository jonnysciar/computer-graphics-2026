#include "Scene/Room1Handler.hpp"
#include "GameStatus.hpp"
#include "InteractionController.hpp"
#include "Scene/HandlerHelper.hpp"
#include "Hud/HudManager.hpp"
#include <string>

Room1Handler::Room1Handler(SceneLoader *sceneLoader, HudManager *hudManager, GameStatus &gs)
    : SceneHandler(sceneLoader, hudManager) {
    interMap = {
        {"key_1", Interactable{.instance = nullptr,
                               .callback =
                                   [](Interactable &i, GameStatus &gs) {
                                       HandlerHelper::hideInstance(i.instance);
                                       gs.getPlayer().pickUp(*i.instance->id);
                                       gs.setLockDoor("door_1_5", false);
                                       return false;
                                   }}},
        {"door_1_2", Interactable{.instance = nullptr,
                                  .callback =
                                      [hudManager](Interactable &i, GameStatus &gs) {
                                          return HandlerHelper::doorCallback(i.instance, gs, hudManager);
                                      }}},
        {"door_1_5", Interactable{.instance = nullptr, .callback = [hudManager](Interactable &i, GameStatus &gs) {
                                      return HandlerHelper::doorCallback(i.instance, gs, hudManager);
                                  }}}};

    setupInteractionController();
}

void Room1Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    HandlerHelper::setPrompt(id, gs, hudManager);
}

void Room1Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->removePrompt();
}
