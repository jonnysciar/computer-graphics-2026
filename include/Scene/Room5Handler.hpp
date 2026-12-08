#pragma once

#include "SceneHandler.hpp"

class Room5Handler : public SceneHandler {
  public:
    Room5Handler(SceneLoader *sceneLoader, HudManager *hudManager);
    ~Room5Handler() override = default;

    void onInteractionReach(std::string_view id, GameStatus &gs) override;

    void offInteractionReach(std::string_view id, GameStatus &gs) override;
};
