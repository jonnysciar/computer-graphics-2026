#pragma once

#include "Listener/Listenable.hpp"

#include <GLFW/glfw3.h>

class GameStatus;

struct MouseState {
    // Position in pixels (window coordinates)
    double pixelX, pixelY;
    // Position in NDC (-1 to +1)
    float ndcX, ndcY;

    // True only on the frame when pressed
    bool leftJustClicked;
    // True only on the frame when released
    bool leftJustReleased;

    MouseState() : pixelX(0.0), pixelY(0.0), ndcX(0.0f), ndcY(0.0f), leftJustClicked(false), leftJustReleased(false) {}
};

struct Key {
    int glfw_key;
    bool isDown;

    explicit Key(int k) : glfw_key(k), isDown(false) {}
};

class InputManager : public Listenable<Key>,
                     public Listenable<GameStatus &, Key>,
                     public Listenable<GameStatus &, MouseState> {
  private:
    GLFWwindow *window;
    int windowWidth;
    int windowHeight;

    // Previous states (for detecting transitions)
    bool prevMouseLeftPressed;

    // Current states (updated every frame)
    MouseState mouseState;

    std::vector<Key> keys = {Key{GLFW_KEY_ESCAPE}, Key{GLFW_KEY_E}, Key{GLFW_KEY_M}, Key{GLFW_KEY_Q},
                             Key{GLFW_KEY_Z},      Key{GLFW_KEY_L}, Key{GLFW_KEY_1}, Key{GLFW_KEY_2},
                             Key{GLFW_KEY_3},      Key{GLFW_KEY_4}, Key{GLFW_KEY_R}, Key{GLFW_KEY_LEFT_SHIFT}};

    // Updates mouse position and button states
    void updateMouseInput(GameStatus &p);

    // Notifies each key on the frame it is released
    void updatePressedKeys(GameStatus &p);

  public:
    InputManager(GLFWwindow *win, int width, int height);

    // To be called once per frame
    void update(GameStatus &p, float deltaT);

    const MouseState &getMouseState() const { return mouseState; }

    // Needed for NDC conversion, call it when the window is resized
    void onResize(int width, int height);
};
