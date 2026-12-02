#pragma once

#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <logc/log.h>

#define NANOVG_GL3
#include <nanovg/nanovg.h>
#include <nanovg/nanovg_gl.h>

#include <stdexcept>
#include <string>
// #include <utility>

#include "gui.hpp"
#include "input.hpp"

namespace oc {

class Viewport {
    bool running = true;
    int width;
    int height;

    SDL_Window* window = nullptr;
    SDL_GLContext glContext = nullptr;
    NVGcontext* vgCtx = nullptr;

    void _cleanup() noexcept {
        if (vgCtx) {
            nvgDeleteGL3(vgCtx);
            vgCtx = nullptr;
        }
        if (glContext) {
            SDL_GL_DestroyContext(glContext);
            glContext = nullptr;
        }
        if (window) {
            SDL_DestroyWindow(window);
            window = nullptr;
        }
        SDL_Quit();
    }

public:
    Viewport(int width, int height, const char* title)
        : width(width), height(height) {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            _cleanup();
            throw std::runtime_error(std::string("SDL_Init: ") +
                                     SDL_GetError());
        }

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

        window = SDL_CreateWindow(title, width, height,
                                  SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
        if (!window) {
            log_fatal("CreateWindow: %s", SDL_GetError());
            _cleanup();
            throw std::runtime_error(std::string("CreateWindow: ") +
                                     SDL_GetError());
        }

        glContext = SDL_GL_CreateContext(window);
        if (!glContext) {
            log_fatal("CreateContext: %s", SDL_GetError());
            _cleanup();
            throw std::runtime_error(std::string("CreateContext: ") +
                                     SDL_GetError());
        }

        if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
            log_fatal("GLAD: failed");
            _cleanup();
            throw std::runtime_error(
                "Failed to load OpenGL functions with GLAD");
        }

        log_trace("GL driver version: %s | GLSL version: %s",
                  glGetString(GL_VERSION),
                  glGetString(GL_SHADING_LANGUAGE_VERSION));
        SDL_GetWindowSizeInPixels(window, &width, &height);

        vgCtx = nvgCreateGL3(NVG_ANTIALIAS | NVG_STENCIL_STROKES);
        if (!vgCtx) {
            log_fatal("Failed to create nanovg context");
            _cleanup();
            throw std::runtime_error(
                "Failed to create NanoVG context for Viewport");
        }
    }

    ~Viewport() { _cleanup(); }

    Viewport(const Viewport&) = delete;
    Viewport& operator=(const Viewport&) = delete;
    Viewport(Viewport&&) = delete;
    Viewport& operator=(Viewport&&) = delete;

    SDL_Window* getWindow() noexcept { return window; }
    SDL_GLContext getGlContext() noexcept { return glContext; }
    NVGcontext* getVGCtx() const noexcept { return vgCtx; }
    int getHeight() const noexcept { return height; }
    int getWidth() const noexcept { return width; }

    void stop() noexcept { running = false; }

    void run(Gui* gui, Input* input, Canvas* canvas) {
        while (running) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    running = false;
                } else if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                    SDL_GetWindowSizeInPixels(window, &width, &height);
                }
                gui->handle(event);
                input->handle(event);
            }
            canvas->update(input, width, height);

            glViewport(0, 0, width, height);
            glClearColor(0.1f, 0.1f, 0.1f, 1.f);
            glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

            nvgBeginFrame(vgCtx, width, height, 1.f);
            canvas->draw();
            nvgEndFrame(vgCtx);

            gui->draw(width, height);

            SDL_GL_SwapWindow(window);
            input->clear();
        }
    }
};

}  // namespace oc
