#pragma once

#include "AnimationController.hpp"
#include <memory>
#include <utility>
#include <vulkan/vulkan.h>
#include <modules/Starter.hpp>
#include <modules/Scene.hpp>

class Door {
  private:
    Instance *instance;
    bool isLocked;
    bool isOpen;
    float openRotation;
    std::unique_ptr<AnimationController> animation;

  public:
    Door() = default;
    Door(Instance *instance, bool islocked, bool isopen, float openRotation,
         std::unique_ptr<AnimationController> animation)
        : instance(instance), isLocked(islocked), isOpen(isopen), openRotation(openRotation),
          animation(std::move(animation)) {};

    bool getIsLocked() const { return isLocked; }
    void setIsLocked(bool islocked) { isLocked = islocked; }
    bool getIsOpen() const { return isOpen; }
    void setIsOpen(bool isopen) { isOpen = isopen; }

    void rotateInstanceY(float angle) {
        if (instance->C == nullptr) {
            return;
        }
        glm::vec3 pivot = glm::vec3(instance->Wm[3]);

        glm::mat4 ti = glm::translate(glm::mat4(1.0f), -pivot);
        glm::mat4 ry = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 tf = glm::translate(glm::mat4(1.0f), pivot);

        instance->Wm = tf * ry * ti * instance->Wm;

        instance->C->setWorldMatrix(instance->Wm);
    }

    bool toggleOpenClose() {
        if (isLocked) {
            return false;
        }

        if (animation != nullptr) {
            animation->play();
            isOpen = !isOpen;
            return false;
        }

        if (!isOpen) {
            rotateInstanceY(openRotation);
        } else {
            rotateInstanceY(-openRotation);
        }

        isOpen = !isOpen;
        return true;
    }

    bool updateAnimation(float deltaT) {
        if (animation == nullptr)
            return false;

        return animation->update(deltaT);
    }

    bool isMoving() const {
        if (animation) {
            return animation->isPlaying();
        }
        return false;
    }
};
