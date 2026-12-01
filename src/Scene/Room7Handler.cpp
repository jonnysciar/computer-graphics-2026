#include "Scene/Room7Handler.hpp"
#include "GameStatus.hpp"
#include "Hud/HudManager.hpp"
#include "Scene/HandlerHelper.hpp"

#include <modules/Scene.hpp>

Room7Handler::Room7Handler(SceneLoader *sceneLoader, HudManager *hudManager, GameStatus &gs)
    : SceneHandler(sceneLoader, hudManager) {
    interMap = {{"door_7_o", Interactable{.instance = nullptr, .callback = [this](Interactable &i, GameStatus &gs) {
                                              const auto &door = gs.getDoor(*i.instance->id);
                                              if (door.getIsLocked() && !gs.getPlayer().hasItem("key_3")) {
                                                  this->hudManager->setPrompt("The door is locked");
                                              }
                                              if (!door.getIsLocked()) {
                                                  gs.setState(GameStatus::State::END);
                                              }
                                              return false;
                                          }}}};

    setupInteractionController();
}

void Room7Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    HandlerHelper::setPrompt(id, gs, hudManager);
}

void Room7Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->removePrompt();
}
