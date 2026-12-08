#include "Scene/Room5Handler.hpp"

#include "GameStatus.hpp"
#include "Scene/HandlerHelper.hpp"
#include "Hud/HudManager.hpp"

#include <modules/Scene.hpp>

Room5Handler::Room5Handler(SceneLoader *sceneLoader, HudManager *hudManager) : SceneHandler(sceneLoader, hudManager) {
    interMap = {{"room5_table_bottles",
                 Interactable{.instance = nullptr, .callback = [hudManager](Interactable &i, GameStatus &gs) {
                                  hudManager->NoteHandler(gs);
                                  return false;
                              }}}};
    setupInteractionController();
}

void Room5Handler::onInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    HandlerHelper::setPrompt(id, gs, hudManager);
}

void Room5Handler::offInteractionReach(std::string_view id, GameStatus &gs) {
    if (!interMap.contains(id))
        return;

    hudManager->removePrompt();
}