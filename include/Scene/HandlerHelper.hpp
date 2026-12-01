#pragma once

#include "GameStatus.hpp"
#include "Hud/HudManager.hpp"
#include "InteractionController.hpp"
#include <string_view>
struct Instance;
struct Interactable;

namespace HandlerHelper {
void hideInstance(Instance *instance);
void sendInstanceToCoordinates(Instance *instance, float x, float y, float z);
bool isTorchPuzzleSatisfied(const std::vector<Torch> &torches);
bool doorCallback(Instance *instance, GameStatus &gs, HudManager *hudManager);
void setPrompt(std::string_view id, GameStatus &gs, HudManager *hudManager);
} // namespace HandlerHelper
