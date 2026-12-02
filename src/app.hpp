#pragma once

#include "canvas.hpp"
#include "gui.hpp"
#include "input.hpp"
#include "viewport.hpp"

namespace oc {

class App {
    Viewport viewport;
    Canvas canvas;
    Gui gui;
    Input input;

public:
    App(int width, int height, const char* title)
        : viewport(width, height, title),
          canvas(viewport.getVGCtx()),
          gui(viewport.getWindow(), viewport.getGlContext(), &canvas) {}

    void run() { viewport.run(&gui, &input, &canvas); }
};

}  // namespace oc
