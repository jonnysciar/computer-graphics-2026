#pragma once

#include <vulkan/vulkan.h>
#include <modules/Starter.hpp>
#include <modules/Scene.hpp>

class Door {
  private:
    bool isLocked;
    bool isOpen;
    float openRotation;

  public:
    Door() = default;
    Door(bool islocked, bool isopen, float openRotation)
        : isLocked(islocked), isOpen(isopen), openRotation(openRotation) {};

    bool getIsLocked() const { return isLocked; }
    void setIsLocked(bool islocked) { isLocked = islocked; }
    bool getIsOpen() const { return isOpen; }
    void setIsOpen(bool isopen) { isOpen = isopen; }

    void rotateInstanceY(Instance &instance, float angle) {
        if (instance.C == nullptr) {
            return;
        }
        glm::vec3 pivot = glm::vec3(instance.Wm[3]);

        glm::mat4 ti = glm::translate(glm::mat4(1.0f), -pivot);
        glm::mat4 ry = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 tf = glm::translate(glm::mat4(1.0f), pivot);

        instance.Wm = tf * ry * ti * instance.Wm;

        instance.C->setWorldMatrix(instance.Wm);
    }

    void toggleOpenClose(Instance &instance) {
        if (isLocked) {
            return;
        }

        if (!isOpen) {
            rotateInstanceY(instance, openRotation);
        } else {
            rotateInstanceY(instance, -openRotation);
        }

        isOpen = !isOpen;
    }
};
