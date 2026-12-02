#include "GameStatus.hpp"
#include "Scene/SceneLoader.hpp"
#include "Door.hpp"
#include "InstanceAnimation.hpp"
#include "modules/Scene.hpp"
#include <algorithm>
#include <iostream>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

std::string_view Settings::shadingString(Settings::Shading shade) {
    switch (shade) {
    case BASIC:
        return "Basic";
    case BLINN_PHONG:
        return "Blinn-Phong";
    case COOK_TORRANCE:
        return "Cook-Torrance";
    }

    return "none";
}

void GameStatus::loadLights(std::string_view jsonFile) {
    std::ifstream ifs(jsonFile.data());
    nlohmann::json json = nlohmann::json::parse(ifs);

    if (!json.contains("lights"))
        return;

    for (auto &l : json.at("lights")) {
        auto p = l.at("position").get<std::array<float, 3>>();
        auto c = l.at("color").get<std::array<float, 3>>();
        torches.push_back(Torch{.id = l.at("id").get<std::string>(),
                                .pos = glm::vec3(p[0], p[1], p[2]),
                                .color = glm::vec3(c[0], c[1], c[2]),
                                .g = l.value("g", 10.0f),
                                .on = l.value("on", true),
                                .room = l.value("room", 0),
                                .interactable = l.value("interactable", true)});
    }
}

void GameStatus::loadDoors(std::string_view jsonFile, SceneLoader *sceneLoader) {
    std::ifstream ifs(jsonFile.data());
    nlohmann::json json = nlohmann::json::parse(ifs);

    if (!json.contains("doors"))
        return;

    const auto &instances = sceneLoader->getInstances();

    for (auto &d : json.at("doors")) {
        auto id = d.at("id").get<std::string>();
        auto inst_it = std::ranges::find_if(instances, [&id](const Instance *inst) { return *inst->id == id; });

        if (inst_it == instances.end()) {
            continue;
        }

        std::unique_ptr<InstanceAnimation> anim;
        if (d.contains("animation")) {
            auto anim_name = d.at("animation").get<std::string>();
            anim = std::make_unique<InstanceAnimation>(*inst_it, sceneLoader->getAnimation(anim_name));
            if (id == "door_1_4") {
                anim->solidWhileMoving = true;
                anim->movingScale = glm::vec3(0.9f, 1.0f, 1.0f);
            }
        }

        doors[id] = Door{*inst_it, d.at("isLocked").get<bool>(), d.at("isOpen").get<bool>(),
                         d.at("openRotation").get<float>(), std::move(anim)};
    }
}

void GameStatus::onEvent(Key key) {
    switch (key.glfw_key) {
    case GLFW_KEY_ESCAPE:
        if (state == State::PAUSE || state == State::SETTINGS) {
            state = State::GAME;
        } else if (state == State::GAME) {
            state = State::PAUSE;
        }
        break;
    case GLFW_KEY_1:
        toggleShadows();
        std::cout << "Shadows are " << (settings.shadows ? "enabled" : "disabled") << std::endl;
        break;
    case GLFW_KEY_2:
        toggleShading();
        std::cout << "Shading is " << settings.shading << std::endl;
        break;
    case GLFW_KEY_3:
        toggleFPS();
        std::cout << "Show FPS is " << (settings.fps ? "enabled" : "disabled") << std::endl;
        break;
    case GLFW_KEY_R:
        lightMapPending = true;
        shadowMapPending = true;
        break;
    default:
        break;
    }
}

Player &GameStatus::getPlayer() { return player; }

const Door &GameStatus::getDoor(const std::string &id) { return doors.at(id); }

void GameStatus::toggleDoor(const std::string &id) {
    if (doors.at(id).toggleOpenClose()) {
        this->lightMapPending = true;
        this->shadowMapPending = true;
    }
}

void GameStatus::setLockDoor(const std::string &id, bool isLocked) { doors.at(id).setIsLocked(isLocked); }

const std::vector<Torch> &GameStatus::getTorches() { return torches; }

void GameStatus::toggleLight(const std::string &id) {
    auto it = std::ranges::find_if(torches, [&id](const Torch &t) { return t.id == id; });
    if (it == torches.end())
        return;

    it->on = !it->on;
    this->lightMapPending = true;
}

std::optional<const Torch *> GameStatus::getTorch(std::string_view id) {
    auto it = std::ranges::find_if(torches, [id](const Torch &t) { return t.id == id; });
    if (it == torches.end())
        return std::nullopt;

    return &(*it);
}

GameStatus::State GameStatus::getState() const { return state; }

void GameStatus::setState(GameStatus::State newState) { state = newState; }

void GameStatus::toggleShadows() {
    settings.shadows = !settings.shadows;
    lightMapPending = true;
}

bool GameStatus::isShadows() const { return settings.shadows; }

void GameStatus::toggleShading() {
    settings.shading = static_cast<Settings::Shading>((settings.shading + 1) % 3);
    lightMapPending = true;
}

Settings::Shading GameStatus::getShading() const { return settings.shading; }

void GameStatus::toggleFPS() { settings.fps = !settings.fps; }

bool GameStatus::isFPS() const { return settings.fps; }

void GameStatus::updateAnimations(float deltaT) {
    bool update = false;
    for (auto &d : doors | std::views::values) {
        update |= d.updateAnimation(deltaT);
    }

    if (update) {
        this->lightMapPending = true;
        this->shadowMapPending = true;
    }
}
