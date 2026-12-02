#include "AnimationController.hpp"

AnimationController::AnimationController(Instance *instance) {
    this->instance = instance;
    clips.clear();
    currentClipName.clear();
    track = nullptr;
    prevTrack = nullptr;
    restWm = instance ? instance->Wm : glm::mat4(1.0f);

    blender.init({{0, -1, 0.0f}});
    playMode = AnimPlayMode::PingPong;
    forward = true;
    playing = false;
    speed = 1.0f;
}

void AnimationController::addClip(const std::string &name, AnimTrack *animTrack, AnimPlayMode defaultMode) {
    if (!animTrack)
        return;

    clips[name] = {animTrack, defaultMode};

    // Automatically select the first added clip so the controller is ready right away
    if (track == nullptr) {
        track = animTrack;
        currentClipName = name;
        playMode = defaultMode;
        forward = (playMode != AnimPlayMode::ReverseOnce);
    }
}

bool AnimationController::setClip(const std::string &name, bool resetTime, bool autoPlay) {
    auto it = clips.find(name);
    if (it == clips.end() || !it->second.track)
        return false;

    prevTrack = nullptr;
    blender.blending = false;

    currentClipName = name;
    track = it->second.track;
    playMode = it->second.defaultMode;
    forward = (playMode != AnimPlayMode::ReverseOnce);

    if (resetTime) {
        blender.segments[0].t = (playMode == AnimPlayMode::ReverseOnce) ? getDuration(track) : 0.0f;
    }

    if (autoPlay) {
        playing = true;
    }

    applyTransform(blender.segments[0].t);
    return true;
}

bool AnimationController::crossFadeTo(const std::string &name, float blendDuration, bool resetTime) {
    auto it = clips.find(name);
    if (it == clips.end() || !it->second.track)
        return false;

    if (track == nullptr) {
        return setClip(name, resetTime, true);
    }

    if (it->second.track == track && !resetTime) {
        playing = true;
        return true;
    }

    prevTrack = track;
    currentClipName = name;
    track = it->second.track;
    playMode = it->second.defaultMode;
    forward = (playMode != AnimPlayMode::ReverseOnce);

    // Seed previous segment with current time so AnimBlender::Sample(AT, AT2) can blend smoothly
    float oldT = blender.segments[0].t;
    blender.init({{0, -1, resetTime ? (forward ? 0.0f : getDuration(track)) : oldT, 0}, {0, -1, oldT, 0}});

    if (blendDuration > 0.0f) {
        blender.blending = true;
        blender.blendPos = 0.0f;
        blender.blendTime = blendDuration;
    } else {
        blender.blending = false;
        prevTrack = nullptr;
    }

    playing = true;
    applyTransform(blender.segments[0].t);
    return true;
}

float AnimationController::getDuration(AnimTrack *t) const {
    if (!t || t->Frames.empty())
        return 0.0f;
    return t->Frames.back().time;
}

void AnimationController::applyTransform(float t) {
    if (!instance || !track)
        return;

    if (t <= 0.0f && !blender.blending) {
        instance->Wm = restWm;
    } else {
        glm::mat4 trackMat =
            (blender.blending && prevTrack != nullptr) ? blender.Sample(track, prevTrack) : blender.Sample(track);
        glm::mat4 scaleMat = glm::scale(glm::mat4(1.0f), activeScale);

        if (usePivot) {
            const glm::vec3 pivot = glm::vec3(restWm[3]);
            instance->Wm = glm::translate(glm::mat4(1.0f), pivot) * trackMat * glm::translate(glm::mat4(1.0f), -pivot) *
                           restWm * scaleMat;
        } else {
            instance->Wm = restWm * trackMat * scaleMat;
        }
    }

    if (instance->C)
        instance->C->setWorldMatrix(instance->Wm);
}

void AnimationController::play() {
    if (!instance || !track)
        return;

    const float duration = getDuration(track);
    float &t = blender.segments[0].t;

    if (playMode == AnimPlayMode::ReverseOnce && t <= 0.0f) {
        t = duration;
        forward = false;
    } else if (playMode == AnimPlayMode::ForwardOnce && t >= duration) {
        t = 0.0f;
        forward = true;
    }

    if (playing && playMode == AnimPlayMode::PingPong) {
        forward = !forward;
    }

    playing = true;
}

void AnimationController::playForward() {
    forward = true;
    playing = true;
}

void AnimationController::playReverse() {
    forward = false;
    playing = true;
}

void AnimationController::pause() { playing = false; }

void AnimationController::stop(bool resetToRest) {
    playing = false;
    blender.blending = false;
    prevTrack = nullptr;
    blender.segments[0].t = 0.0f;
    forward = (playMode != AnimPlayMode::ReverseOnce);
    if (resetToRest)
        applyTransform(0.0f);
}

void AnimationController::setTime(float t) {
    const float duration = getDuration(track);
    blender.segments[0].t = glm::clamp(t, 0.0f, duration);
    applyTransform(blender.segments[0].t);
}

void AnimationController::setNormalizedTime(float alpha) {
    setTime(glm::clamp(alpha, 0.0f, 1.0f) * getDuration(track));
}

float AnimationController::getTime() const { return blender.segments[0].t; }

bool AnimationController::update(float dt) {
    if (!playing || !instance || !track)
        return false;

    const float duration = getDuration(track);
    if (duration <= 0.0f) {
        playing = false;
        if (onFinished)
            onFinished(currentClipName);
        return true;
    }

    const float step = dt * speed;
    float &t = blender.segments[0].t;
    bool finished = false;

    // Advance blend timer if cross-fading
    if (blender.blending) {
        blender.blendPos += dt;
        if (blender.blendPos >= blender.blendTime) {
            blender.blending = false;
            prevTrack = nullptr;
        }
    }

    if (playMode == AnimPlayMode::Loop) {
        t += forward ? step : -step;
        if (t < 0.0f)
            t = std::fmod(t, duration) + duration;
        else if (t >= duration)
            t = std::fmod(t, duration);
    } else {
        t += forward ? step : -step;
        if (forward && t >= duration) {
            t = duration;
            playing = false;
            finished = true;
        } else if (!forward && t <= 0.0f) {
            t = 0.0f;
            playing = false;
            finished = true;
        }
    }

    applyTransform(t);

    if (finished) {
        if (playMode == AnimPlayMode::PingPong)
            forward = !forward;
        if (onFinished)
            onFinished(currentClipName);
    }

    return finished;
}