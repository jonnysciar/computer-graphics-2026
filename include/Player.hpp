#pragma once

#include "Listener/Listener.hpp"
#include "InputManager.hpp"

#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <modules/Starter.hpp>
#include <modules/Colliders.hpp>
#include <modules/Animations.hpp>

#include <string>
#include <unordered_set>

struct Clip {
    std::string_view name;
    float duration;
    glm::vec3 offset;
    bool oneshot;
    AnimBlender ab;
    SkeletalAnimation ska;

    float getCurrentT() { return ab.segments[ab.cur].t; }

    bool isFinished() { return oneshot && getCurrentT() > duration; }
};

class Player : public Listener<Key> {
    static constexpr float BODY_HALF_WIDTH = 1.0f;
    static constexpr float BODY_BELOW = 4.0f;
    static constexpr float BODY_ABOVE = 0.4f;
    static constexpr float REACH_RADIUS = 3.0f;
    static constexpr int N_CLIPS = 4;

    bool animated = false;
    int currClip = 0;
    int baseClip = 0;

    Clip clips[N_CLIPS] = {
        Clip{.name = "relax", .duration = 2.0f, .offset = glm::vec3(0.0f, -1.7f, -0.5f), .oneshot = false},
        Clip{.name = "push.R", .duration = 0.8f, .offset = glm::vec3(0.0f, -1.7f, -0.2f), .oneshot = true},
        Clip{.name = "finger_gun_idle", .duration = 2.0f, .offset = glm::vec3(0.0f, -1.7f, -0.5f), .oneshot = false},
        Clip{.name = "finger_gun_fire", .duration = 0.5f, .offset = glm::vec3(0.0f, -1.7f, -0.5f), .oneshot = true},
    };

  public:
    glm::vec3 pos = glm::vec3(0.0f, 4.5f, 10.0f);
    Collider bodyCollider;
    Collider reachCollider;
    std::unordered_set<std::string> collectedItems;
    std::vector<glm::mat4> *TMsp = nullptr;

    Player() {
        bodyCollider.initAABB(-BODY_HALF_WIDTH, -BODY_BELOW, -BODY_HALF_WIDTH, BODY_HALF_WIDTH, BODY_ABOVE,
                              BODY_HALF_WIDTH);
        reachCollider.initSphere(0.0f, 0.0f, 0.0f, REACH_RADIUS);
    }

    void setAnimations(Animations *animations) {
        if (!animations)
            return;

        for (int i = 0; i < N_CLIPS; i++) {
            clips[i].ab.init({{0, -1, 0.0f, 0}});
            clips[i].ska.init(animations, 1, clips[i].name.data(), 0);
        }
        animated = true;
    }

    void update(float deltaT) {
        glm::mat4 matrix = glm::translate(glm::mat4(1.0f), pos);
        bodyCollider.setWorldMatrix(matrix);
        reachCollider.setWorldMatrix(matrix);

        if (!animated)
            return;

        clips[currClip].ab.Advance(deltaT);
        clips[currClip].ska.Sample(clips[currClip].ab);
        TMsp = clips[currClip].ska.getTransformMatrices();

        if (clips[currClip].isFinished()) {
            setClip(baseClip);
        }
    }

    void pickUp(std::string_view id) { collectedItems.emplace(id); }

    bool hasItem(const std::string &id) const { return collectedItems.contains(id); }

    int countItems() const { return static_cast<int>(collectedItems.size()); }

    glm::vec3 &getOffset() { return clips[currClip].offset; }

    void setClip(int num) {
        currClip = num;
        clips[currClip].ab.init({{0, -1, 0.0f, 0}});
    }

    void onEvent(Key key) override {
        switch (key.glfw_key) {
        case GLFW_KEY_Q:
            pos.y += 1.0;
            break;
        case GLFW_KEY_Z:
            pos.y -= 1.0;
            break;
        case GLFW_KEY_LEFT_SHIFT:
            if (baseClip == 2)
                setClip(3);
            break;
        case GLFW_KEY_L:
            baseClip = (baseClip + 2) % N_CLIPS;
            setClip(baseClip);
            break;
        default:
            break;
        }
    }
};
