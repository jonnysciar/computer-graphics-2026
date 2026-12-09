#include "GameStatus.hpp"
#include "AnimationController.hpp"
#include "Scene/SceneLoader.hpp"
#include "Door.hpp"
#include "Scene/Room5Handler.hpp"
#include "modules/Scene.hpp"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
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

        std::unique_ptr<AnimationController> anim;
        if (d.contains("animation")) {
            auto anim_name = d.at("animation").get<std::string>();
            anim = std::make_unique<AnimationController>(*inst_it);
            anim->addClip(anim_name, sceneLoader->getAnimation(anim_name));
            if (id == "door_1_4") {
                anim->activeScale = glm::vec3(0.9f, 1.0f, 1.0f);
            }
        }

        doors[id] = Door{*inst_it, d.at("isLocked").get<bool>(), d.at("isOpen").get<bool>(),
                         d.at("openRotation").get<float>(), std::move(anim)};
    }
}

void GameStatus::loadGhost(SceneLoader *sceneLoader) {
    const auto &instances = sceneLoader->getInstances();
    auto ghostIt = std::ranges::find_if(instances, [](const Instance *inst) { return *inst->id == "ghost_7"; });
    Animations *animations = sceneLoader->getGhostAnimations();
    if (ghostIt == instances.end() || animations == nullptr)
        return;

    GhostMap map;
    for (const auto &[room, box] : sceneLoader->getRoomBounds()) {
        map.rooms[room] = {glm::vec2(box.xMin, box.zMin), glm::vec2(box.xMax, box.zMax)};
    }

    // "door_<a>_<b>" joins rooms a and b ("o" is outside); the doors are still closed, so their colliders fill
    // the doorways
    for (const Instance *inst : instances) {
        const std::string &id = *inst->id;
        if (!id.starts_with("door_") || id.size() < 8 || !std::isdigit(id[5]) || !std::isdigit(id[7]) || !inst->C)
            continue;

        const AABBextents box = inst->C->getExtents();
        map.doorways.push_back(
            {id[5] - '0', id[7] - '0', glm::vec2((box.xMin + box.xMax) * 0.5f, (box.zMin + box.zMax) * 0.5f)});
    }

    ghost = std::make_unique<Ghost>(*ghostIt, animations, std::move(map));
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
        shadowMapPending = settings.shadows;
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
        this->shadowMapPending = settings.shadows;
    }

    // opening the door of Room7 wakes the ghost up
    if (id == "door_6_7" && ghost && doors.at(id).getIsOpen())
        ghost->activate();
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

const Ghost *GameStatus::getGhost() const { return ghost.get(); }

GameStatus::State GameStatus::getState() const { return state; }

void GameStatus::setState(GameStatus::State newState) { state = newState; }

void GameStatus::toggleShadows() {
    settings.shadows = !settings.shadows;
    lightMapPending = true;
    shadowMapPending = settings.shadows;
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

    update |= std::ranges::any_of(doors, [](const auto &p) { return p.second.isMoving(); });

    if (update) {
        this->lightMapPending = true;
        this->shadowMapPending = settings.shadows;
    }

    // the ghost is not in the light map: moving it does not bake it again
    if (ghost && state == State::GAME)
        ghost->update(deltaT, player.pos);
}
