#pragma once

#include "Listener/Listener.hpp"
#include "Player.hpp"
#include "Door.hpp"
#include "Ghost.hpp"
#include <optional>

class SceneLoader;

struct Settings {
    enum Shading {
        BASIC = 0,
        BLINN_PHONG = 1,
        COOK_TORRANCE = 2,
    };
    bool shadows = false;
    Shading shading = BASIC;
    bool fps = false;

    static std::string_view shadingString(Shading shade);
};

struct Torch {
    static constexpr float CUTOFF = 1e-4f;
    static constexpr float BETA = 2.0f;
    std::string id;
    glm::vec3 pos;
    glm::vec3 color;
    float g;
    bool on;
    int room;
    bool interactable;

    float radius() {
        float maxC = glm::max(color.r, glm::max(color.g, color.b));
        return g * std::pow(maxC / CUTOFF, 1.0f / BETA);
    }
};

class GameStatus : public Listener<Key> {
  public:
    enum class State { NONE, INTRO, NOTE, START, GAME, PAUSE, SETTINGS, END };

    void loadLights(std::string_view jsonFile);
    void loadDoors(std::string_view jsonFile, SceneLoader *sceneLoader);
    // Call after loadDoors; without the ghost_7 instance there is no ghost
    void loadGhost(SceneLoader *sceneLoader);
    void onEvent(Key key) override;

    Player &getPlayer();
    const Door &getDoor(const std::string &id);
    void toggleDoor(const std::string &id);
    void setLockDoor(const std::string &id, bool isLocked);
    const std::vector<Torch> &getTorches();
    void toggleLight(const std::string &id);
    std::optional<const Torch *> getTorch(std::string_view id);
    const Ghost *getGhost() const;

    State getState() const;
    void setState(State newState);
    void toggleShadows();
    bool isShadows() const;
    void toggleShading();
    Settings::Shading getShading() const;
    void toggleFPS();
    bool isFPS() const;

    void updateAnimations(float deltaT);

    bool lightMapPending = true;
    bool lightMapRunning = false;
    bool shadowMapPending = true;

  private:
    Player player{};
    Settings settings{};
    std::vector<Torch> torches;
    std::map<std::string, Door> doors;
    std::unique_ptr<Ghost> ghost;

    State state{State::START};
};
