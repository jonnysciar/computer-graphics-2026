#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <modules/Starter.hpp>
#include <modules/Scene.hpp>
#include <modules/Animations.hpp>

enum class AnimPlayMode {
    // Plays 0 -> duration once
    ForwardOnce,
    // Plays duration -> 0 once
    ReverseOnce,
    // Reverses direction between 0 and duration
    PingPong,
    // Continuously loops 0 -> duration
    Loop
};

struct AnimClipEntry {
    AnimTrack *track = nullptr;
    AnimPlayMode defaultMode = AnimPlayMode::PingPong;
};

// Multi-track animation controller for a single scene Instance.
class AnimationController {
  private:
    Instance *instance = nullptr;
    std::unordered_map<std::string, AnimClipEntry> clips;

    std::string currentClipName;
    AnimTrack *track = nullptr;
    AnimTrack *prevTrack = nullptr;

    AnimBlender blender;
    glm::mat4 restWm{1.0f};

    AnimPlayMode playMode = AnimPlayMode::PingPong;
    bool forward = true;
    bool playing = false;
    float speed = 1.0f;

    std::function<void(const std::string &)> onFinished;

    float getDuration(AnimTrack *t) const;
    void applyTransform(float t);

  public:
    glm::vec3 activeScale{1.0f};
    bool usePivot = true;

    AnimationController() = default;
    explicit AnimationController(Instance *instance);

    // Registers a named track/clip for this instance
    void addClip(const std::string &name, AnimTrack *animTrack, AnimPlayMode defaultMode = AnimPlayMode::PingPong);

    // Switches active clip immediately (optionally resetting time to 0)
    bool setClip(const std::string &name, bool resetTime = true, bool autoPlay = false);

    // Cross-fades from the current track to another named track over blendDuration seconds
    bool crossFadeTo(const std::string &name, float blendDuration, bool resetTime = true);

    void play();
    void playForward();
    void playReverse();
    void pause();
    void stop(bool resetToRest = true);

    void setTime(float t);
    void setNormalizedTime(float alpha);

    void setPlayMode(AnimPlayMode mode) { playMode = mode; }
    void setSpeed(float s) { speed = s; }
    void setOnFinished(std::function<void(const std::string &)> cb) { onFinished = std::move(cb); }

    bool update(float dt);

    Instance *getInstance() const { return instance; }
    AnimTrack *getTrack() const { return track; }
    const std::string &getCurrentClip() const { return currentClipName; }
    float getTime() const;
    bool isPlaying() const { return playing; }
    bool isForward() const { return forward; }
};