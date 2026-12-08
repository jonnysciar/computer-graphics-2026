#include "Scene/HandlerHelper.hpp"
#include "GameStatus.hpp"
#include "InteractionController.hpp"

#include <modules/Starter.hpp>
#include <modules/Scene.hpp>
#include <string_view>

namespace HandlerHelper {
void hideInstance(Instance *instance) {
    instance->Wm = glm::translate(glm::mat4(1), glm::vec3(0.0f, -1000.0f, 0.0f));
    instance->C->setWorldMatrix(instance->Wm);
}
void sendInstanceToCoordinates(Instance *instance, float x, float y, float z) {
    instance->Wm = glm::translate(glm::mat4(1), glm::vec3(x, y, z));
    instance->Wm = glm::scale(instance->Wm, glm::vec3(0.1f, 3.0f, 2.0f));
    instance->C->setWorldMatrix(instance->Wm);
}
bool isTorchPuzzleSatisfied(const std::vector<Torch> &torches) {
    for (const Torch &torch : torches) {
        if ((torch.id == "flame_2_1" || torch.id == "flame_2_3") && !torch.on) {
            return false;
        }
        if ((torch.id == "flame_2_2" || torch.id == "flame_2_4") && torch.on) {
            return false;
        }
    }
    return true;
}

bool doorCallback(Instance *instance, GameStatus &gs, HudManager *hudManager) {
    if (gs.getDoor(*instance->id).getIsLocked()) {
        hudManager->setPrompt("The door is locked");
        return false;
    }

    gs.toggleDoor(*instance->id);
    gs.getPlayer().setClip(1);
    return true;
}

void setPrompt(std::string_view id, GameStatus &gs, HudManager *hudManager) {
    static std::string text;

    text = "Press E to pick up";
    if (id.starts_with("door")) {
        const auto &door = gs.getDoor(id.data());
        bool open = door.getIsOpen();
        text = std::string{"Press E to "} + (open ? "close" : "open");
    }

    if (id.starts_with("flame")) {
        auto t_opt = gs.getTorch(id);
        if (t_opt) {
            text = std::string{"Press E to "} + (t_opt.value()->on ? "extinguish" : "light");
        }
    }

    if (id == "room5_table_bottles") {
        text = std::string{"Press E to read the book's page"};
    }

    hudManager->setPrompt(text);
}
} // namespace HandlerHelper
