#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <glm/glm.hpp>

namespace oc {

class Input {
public:
    struct Mouse {
        glm::vec2 pos = {};
        glm::vec2 delta = {};
        glm::vec2 wheel = {};

        bool isLeftDown = false, isMiddleDown = false, isRightDown = false;
        bool wasLeftDown = false, wasMiddleDown = false, wasRightDown = false;
        bool wasLeftUp = false, wasMiddleUp = false, wasRightUp = false;
    };

    struct Bindings {
        SDL_Scancode select = SDL_SCANCODE_S;
        SDL_Scancode brush = SDL_SCANCODE_B;
        SDL_Scancode eraser = SDL_SCANCODE_E;
    } bindings;

private:
    std::array<bool, SDL_SCANCODE_COUNT> held = {};
    std::array<bool, SDL_SCANCODE_COUNT> pressed = {};
    std::array<bool, SDL_SCANCODE_COUNT> released = {};

    Mouse mouse;

public:
    void handleEvent(const SDL_Event& event) {
        if (event.type == SDL_EVENT_KEY_DOWN) {
            if (!event.key.repeat && !held[event.key.scancode]) {
                pressed[event.key.scancode] = true;
            }
            held[event.key.scancode] = true;

        } else if (event.type == SDL_EVENT_KEY_UP) {
            held[event.key.scancode] = false;
            released[event.key.scancode] = true;
        }

        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            mouse.pos = glm::vec2(event.motion.x, event.motion.y);
            mouse.delta += glm::vec2(event.motion.xrel, event.motion.yrel);

        } else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            glm::vec2 wheel(event.wheel.x, event.wheel.y);
            if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
                wheel = -wheel;
            }
            mouse.wheel += wheel;

        } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            switch (event.button.button) {
                case SDL_BUTTON_LEFT:
                    if (!mouse.isLeftDown) {
                        mouse.wasLeftDown = true;
                    }
                    mouse.isLeftDown = true;
                    break;
                case SDL_BUTTON_MIDDLE:
                    if (!mouse.isMiddleDown) {
                        mouse.wasMiddleDown = true;
                    }
                    mouse.isMiddleDown = true;
                    break;
                case SDL_BUTTON_RIGHT:
                    if (!mouse.isRightDown) {
                        mouse.wasRightDown = true;
                    }
                    mouse.isRightDown = true;
                    break;
                default:
                    break;
            }

        } else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            switch (event.button.button) {
                case SDL_BUTTON_LEFT:
                    if (mouse.isLeftDown) {
                        mouse.wasLeftUp = true;
                    }
                    mouse.isLeftDown = false;
                    break;
                case SDL_BUTTON_MIDDLE:
                    if (mouse.isMiddleDown) {
                        mouse.wasMiddleUp = true;
                    }
                    mouse.isMiddleDown = false;
                    break;
                case SDL_BUTTON_RIGHT:
                    if (mouse.isRightDown) {
                        mouse.wasRightUp = true;
                    }
                    mouse.isRightDown = false;
                    break;
                default:
                    break;
            }
        }

        if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
            held.fill(false);
            if (mouse.isLeftDown) {
                mouse.wasLeftUp = true;
                mouse.isLeftDown = false;
            }
            if (mouse.isMiddleDown) {
                mouse.wasMiddleUp = true;
                mouse.isMiddleDown = false;
            }
            if (mouse.isRightDown) {
                mouse.wasRightUp = true;
                mouse.isRightDown = false;
            }
        }
    }

    void clear() {
        pressed.fill(false);
        released.fill(false);

        mouse.delta = {0.f, 0.f};
        mouse.wheel = {0.f, 0.f};

        mouse.wasLeftDown = mouse.wasMiddleDown = mouse.wasRightDown = false;
        mouse.wasLeftUp = mouse.wasMiddleUp = mouse.wasRightUp = false;
    }

    bool isPressed(SDL_Scancode scancode) const { return held[scancode]; }

    bool wasPressed(SDL_Scancode scancode) const { return pressed[scancode]; }

    Mouse getMouse() const { return mouse; }
};

}  // namespace oc
