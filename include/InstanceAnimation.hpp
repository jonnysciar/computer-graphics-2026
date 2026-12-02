#pragma once

#include <modules/Starter.hpp>
#include <modules/Scene.hpp>
#include <modules/Animations.hpp>

// Plays a track on an instance around its origin, forward to open it and backward to close it.
class InstanceAnimation {
  private:
    Instance *instance;
    AnimTrack *track;
    AnimBlender blender;
    glm::mat4 restWm;
    bool opening = false;
    bool moving = false;

  public:
    // true while the player can walk through the instance
    bool passable = false;

    // true if the instance blocks the player even while it moves
    bool solidWhileMoving = false;

    // local scale applied when the instance is not at rest, e.g. to keep it from overlapping a wall
    glm::vec3 movingScale{1.0f};

    InstanceAnimation(Instance *instance, AnimTrack *track);

    void toggle();

    // Returns true when the animation ends
    bool update(float dt);

    Instance *getInstance() const { return instance; }
    bool isOpening() const { return opening; }
    bool isMoving() const { return moving; }
};
