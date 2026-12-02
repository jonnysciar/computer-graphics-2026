#include "InstanceAnimation.hpp"

InstanceAnimation::InstanceAnimation(Instance *instance, AnimTrack *track)
    : instance(instance), track(track), restWm(instance->Wm) {
    blender.init({{0, -1, 0.0f}});
}

void InstanceAnimation::toggle() {
    opening = !opening;
    moving = true;
}

bool InstanceAnimation::update(float dt) {
    if (!moving)
        return false;

    const float duration = track->Frames.back().time;
    float &t = blender.segments[0].t;
    blender.Advance(opening ? dt : -dt);
    t = glm::clamp(t, 0.0f, duration); // the Starter always loops: past the last keyframe it goes back to the first
    moving = opening ? t < duration : t > 0.0f;

    const glm::vec3 pivot = glm::vec3(restWm[3]);
    instance->Wm = t > 0.0f
                       ? glm::translate(glm::mat4(1.0f), pivot) * blender.Sample(track) *
                             glm::translate(glm::mat4(1.0f), -pivot) * restWm * glm::scale(glm::mat4(1.0f), movingScale)
                       : restWm;
    if (instance->C)
        instance->C->setWorldMatrix(instance->Wm);

    return !moving;
}
