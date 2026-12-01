#include "Scene/Room6Handler.hpp"
#include "Hud/HudManager.hpp"
#include "Scene/HandlerHelper.hpp"

#include <modules/Scene.hpp>

Room6Handler::Room6Handler(SceneLoader *sceneLoader, HudManager *hudManager, GameStatus &gs)
    : SceneHandler(sceneLoader, hudManager) {
    interMap = {
        {"door_5_6", Interactable{.instance = nullptr,
                                  .callback =
                                      [hudManager](Interactable &i, GameStatus &gs) {
                                          return HandlerHelper::doorCallback(i.instance, gs, hudManager);
                                      }}},
        {"door_6_7", Interactable{.instance = nullptr, .callback = [hudManager](Interactable &i, GameStatus &gs) {
                                      return HandlerHelper::doorCallback(i.instance, gs, hudManager);
                                  }}}};

    setupInteractionController();
}

void Room6Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    HandlerHelper::setPrompt(id, gs, hudManager);
}

void Room6Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->removePrompt();
}
