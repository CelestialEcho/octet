#pragma once

#include <glad/glad.h>

#include <glm/glm.hpp>
#define NANOVG_GL3
#include <nanovg/nanovg.h>
#include <nanovg/nanovg_gl.h>

namespace oc {

class Tool {
public:
    enum class Type : glm::uint8 { SELECT = 0, BRUSH, ERASER };

private:
    Type type;
    NVGcolor color;
    int size;

public:
    Tool(Type type = Tool::Type::BRUSH,
         NVGcolor color = nvgRGBA(255, 255, 255, 255), int size = 2)
        : type(type), color(color), size(size) {}

    Type& getType() noexcept { return type; }
    NVGcolor& getColor() noexcept { return color; }
    int& getSize() noexcept { return size; }
};

}  // namespace oc