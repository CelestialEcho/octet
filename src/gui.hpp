#pragma once

#include <SDL3/SDL.h>
#include <imgui/imgui.h>
#include <imgui/imgui_impl_opengl3.h>
#include <imgui/imgui_impl_sdl3.h>

#include <stdexcept>

#include "canvas.hpp"
#include "imgui_ex.hpp"

#define PANEL_WIDTH 200.f

namespace oc {

class Gui {
    ImGuiContext* imguiCtx = nullptr;
    bool sdlBackend = false;
    bool glBackend = false;

    Canvas* canvas = nullptr;

    inline void _cleanup() noexcept {
        if (glBackend) {
            ImGui_ImplOpenGL3_Shutdown();
            glBackend = false;
        }
        if (sdlBackend) {
            ImGui_ImplSDL3_Shutdown();
            sdlBackend = false;
        }
        if (imguiCtx) {
            ImGui::DestroyContext(imguiCtx);
            imguiCtx = nullptr;
        }
    }

    void drawSidePanel(float panelHeight) {
        ImGui::SetNextWindowPos(ImVec2(-1, -1));
        ImGui::SetNextWindowSize(ImVec2(PANEL_WIDTH, panelHeight + 1));
        ImGui::Begin("main", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoNav);

        drawColorSettings();
        drawBrushSettings();

        ImGui::End();
    }

    void drawColorSettings() {
        ImGui::SeparatorText("Color settings");
        ImGui::ColorPicker4("##BColor", canvas->getTool().getColor().rgba);
        ImGuiEx::SectionGap();
    }

    void drawBrushSettings() {
        ImGui::SeparatorText("Brush settings");
        ImGuiEx::BrushSize("Size", &canvas->getTool().getSize(), 1, 100);
        ImGui::Checkbox("Eraser", &canvas->getEraser());
        ImGuiEx::SectionGap();
    }

public:
    Gui(SDL_Window* window, SDL_GLContext glContext, Canvas* canvas) {
        IMGUI_CHECKVERSION();
        imguiCtx = ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.IniFilename = nullptr;

        ImGui::StyleColorsDark();

        if (!ImGui_ImplSDL3_InitForOpenGL(window, glContext)) {
            _cleanup();
            throw std::runtime_error("Failed to init ImGui SDL3 backend");
        }
        sdlBackend = true;

        if (!ImGui_ImplOpenGL3_Init(nullptr)) {
            _cleanup();
            throw std::runtime_error("Failed to init ImGui OpenGL3 backend");
        }
        glBackend = true;

        this->canvas = canvas;
    }

    ~Gui() { _cleanup(); }

    Gui(const Gui&) = delete;
    Gui& operator=(const Gui&) = delete;
    Gui(Gui&&) = delete;
    Gui& operator=(Gui&&) = delete;

    void draw(float /*winWidth*/, float winHeight) noexcept {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        drawSidePanel(winHeight);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void handleInput(const SDL_Event& event) noexcept {
        ImGui_ImplSDL3_ProcessEvent(&event);
    }
};

}  // namespace oc