#pragma once

#include "AnimationController.hpp"
#include "uniform_buffers.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <map>
#include <string>
#include <utility>
#include <vector>

// Rooms and doorways of the castle on the XZ plane, used by the ghost to move from room to room
struct GhostMap {
    struct Room {
        glm::vec2 min;
        glm::vec2 max;

        bool contains(glm::vec2 p) const { return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y; }
        glm::vec2 center() const { return (min + max) * 0.5f; }
    };

    struct Doorway {
        int a;
        int b;
        glm::vec2 center;

        int other(int room) const { return room == a ? b : a; }
    };

    std::map<int, Room> rooms;
    std::vector<Doorway> doorways;

    // Rooms overlap on their shared walls: the current room is kept while p is still inside it
    int roomAt(glm::vec2 p, int current) const {
        if (auto it = rooms.find(current); it != rooms.end() && it->second.contains(p))
            return current;
        for (const auto &[id, room] : rooms) {
            if (room.contains(p))
                return id;
        }
        return current;
    }

    // First doorway on the shortest path from one room to another (breadth-first search), nullptr if none
    const Doorway *nextDoorway(int from, int to) const {
        std::map<int, const Doorway *> firstStep{{from, nullptr}};
        std::deque<int> queue{from};
        while (!queue.empty()) {
            const int room = queue.front();
            queue.pop_front();
            if (room == to)
                return firstStep.at(room);

            for (const auto &d : doorways) {
                if (d.a != room && d.b != room)
                    continue;
                const int next = d.other(room);
                if (firstStep.contains(next))
                    continue;
                firstStep[next] = room == from ? &d : firstStep.at(room);
                queue.push_back(next);
            }
        }
        return nullptr;
    }

    // Unit vector from the doorway into the given room, along the axis that crosses the wall
    glm::vec2 into(const Doorway &d, int room) const {
        const glm::vec2 v = rooms.at(room).center() - d.center;
        return std::abs(v.x) > std::abs(v.y) ? glm::vec2(v.x > 0.0f ? 1.0f : -1.0f, 0.0f)
                                             : glm::vec2(0.0f, v.y > 0.0f ? 1.0f : -1.0f);
    }
};

// The ghost waits until activated, then chases the player through the rooms, attacks when close and disappears.
// Distances and directions are on the XZ plane: the player's position is at eye height, the ghost's at its feet.
class Ghost {
  public:
    enum class State { Waiting, Chasing, Attacking, Gone };

    static constexpr float SPEED = 5.5f;
    static constexpr float ATTACK_RANGE = 3.0f;
    static constexpr float DOORWAY_PUSH = 2.0f;
    static constexpr float WAYPOINT_RADIUS = 0.5f;
    static constexpr float MAX_DT = 0.1f;

  private:
    enum Clip { IDLE, WALK, ATTACK, CLIP_COUNT };

    Instance *instance;
    GhostMap map;
    std::array<SkeletalAnimation, CLIP_COUNT> clips;
    AnimBlender blender;
    float attackDuration = 0.0f;

    State state = State::Waiting;
    glm::vec2 pos{0.0f};
    float baseY = 0.0f;
    float yaw = 0.0f;
    float scale = 1.0f;
    int room = 0;
    int playerRoom = 0;
    const GhostMap::Doorway *crossing = nullptr;
    float clock = 0.0f;

    std::array<glm::mat4, MAX_JOINTS> bones;

    Clip clip() const { return state == State::Chasing ? WALK : state == State::Attacking ? ATTACK : IDLE; }

    void setState(State s) {
        state = s;
        blender.segments[0].t = 0.0f;
    }

    void moveTowards(glm::vec2 target, float dt) {
        const glm::vec2 d = target - pos;
        const float len = glm::length(d);
        if (len < 1e-4f)
            return;
        pos += d / len * std::min(len, SPEED * dt);
        // the model faces +Z
        yaw = std::atan2(d.x, d.y);
    }

    void chase(glm::vec2 player, float dt) {
        room = map.roomAt(pos, room);
        playerRoom = map.roomAt(player, playerRoom);

        if (room == playerRoom && glm::distance(pos, player) <= ATTACK_RANGE) {
            const glm::vec2 d = player - pos;
            yaw = std::atan2(d.x, d.y);
            setState(State::Attacking);
            return;
        }

        const GhostMap::Doorway *doorway = room == playerRoom ? nullptr : map.nextDoorway(room, playerRoom);
        if (doorway == nullptr) {
            crossing = nullptr;
            moveTowards(player, dt);
            return;
        }

        // reach the middle of the doorway, then walk on until the next room becomes the current one
        if (crossing != doorway) {
            crossing = nullptr;
            if (glm::distance(pos, doorway->center) <= std::max(WAYPOINT_RADIUS, SPEED * dt))
                crossing = doorway;
        }
        const glm::vec2 target =
            crossing ? doorway->center + map.into(*doorway, doorway->other(room)) * DOORWAY_PUSH : doorway->center;
        moveTowards(target, dt);
    }

    void pose() {
        if (state == State::Gone) {
            // beyond the far plane
            instance->Wm = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1000.0f, 0.0f));
            return;
        }

        clips[clip()].Sample(blender);
        const std::vector<glm::mat4> &m = *clips[clip()].getTransformMatrices();
        std::copy_n(m.begin(), std::min<std::size_t>(m.size(), MAX_JOINTS), bones.begin());

        instance->Wm = glm::translate(glm::mat4(1.0f), glm::vec3(pos.x, baseY, pos.y)) *
                       glm::rotate(glm::mat4(1.0f), yaw, glm::vec3(0.0f, 1.0f, 0.0f)) *
                       glm::scale(glm::mat4(1.0f), glm::vec3(scale));
    }

  public:
    // The animations must hold the clips Idle, Walk and Attack of the instance's model
    Ghost(Instance *instance, Animations *animations, GhostMap map) : instance(instance), map(std::move(map)) {
        bones.fill(glm::mat4(1.0f));

        const glm::mat4 &rest = instance->Wm;
        pos = glm::vec2(rest[3].x, rest[3].z);
        baseY = rest[3].y;
        scale = glm::length(glm::vec3(rest[0]));
        const glm::vec3 forward = glm::vec3(rest[2]);
        yaw = std::atan2(forward.x, forward.z);
        room = this->map.roomAt(pos, 0);

        const char *names[CLIP_COUNT] = {"Idle", "Walk", "Attack"};
        for (int c = 0; c < CLIP_COUNT; c++) {
            clips[c].init(animations, 1, names[c]);
        }
        // the Starter needs joint node ids below the joint count, so node 0 is always animated
        attackDuration = animations->getAnim(std::string(names[ATTACK]) + "#0")->Frames.back().time;

        blender.init({{0, -1, 0.0f, 0}});
        setState(State::Waiting);
        pose();
    }

    Ghost(const Ghost &) = delete;
    Ghost &operator=(const Ghost &) = delete;

    void activate() {
        if (state == State::Waiting)
            setState(State::Chasing);
    }

    void update(float dt, const glm::vec3 &playerPos) {
        if (state == State::Gone)
            return;

        dt = std::min(dt, MAX_DT);
        clock += dt;

        if (state == State::Chasing)
            chase(glm::vec2(playerPos.x, playerPos.z), dt);

        blender.Advance(dt);
        // the attack ends on its last keyframe (the Starter would loop back to the first one)
        if (state == State::Attacking && blender.segments[0].t >= attackDuration)
            setState(State::Gone);
        pose();
    }

    State getState() const { return state; }
    bool isGone() const { return state == State::Gone; }
    const std::array<glm::mat4, MAX_JOINTS> &getBones() const { return bones; }

    glm::vec3 getEmission() const {
        return state == State::Attacking ? glm::vec3(1.4f, 1.35f, 1.5f) : glm::vec3(0.8f, 0.9f, 1.05f);
    }

    float getAlpha() const { return 0.72f + 0.08f * std::sin(clock * 3.0f); }
};
