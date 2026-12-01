#pragma once

#include <logc/log.h>
#include <glm/glm.hpp>
#include <glad/glad.h>

#define NANOVG_GL3
#include <nanovg/nanovg.h>
#include <nanovg/nanovg_gl.h>

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace oc {

class Canvas {
public:
    struct Camera {
        glm::dvec2 pos = { 0, 0 };
        float zoom = 1.f;
    };

    struct Brush {
        NVGcolor color = nvgRGBA(0, 0, 0, 255);
        int size = 4;
    };

    struct Stroke {
        std::uint16_t id;
        glm::dvec2 pos;
        Brush usedBrush;
    };

private:
    bool eraserEnabled = false;
    Camera localCamera;
    Brush brush;

    NVGcontext* vgCtx = nullptr;

    std::vector<Stroke> strokeBuffer;

public:
    explicit Canvas(NVGcontext* vg) : vgCtx(vg) {
        if (!vg) {
            log_fatal("Canvas: null NanoVG context");
            throw std::invalid_argument("Canvas requires a valid NanoVG context");
        }
    }

    ~Canvas() = default;

    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    Canvas(Canvas&& other) noexcept
        : eraserEnabled(other.eraserEnabled),
          localCamera(other.localCamera),
          brush(other.brush),
          vgCtx(other.vgCtx),
          strokeBuffer(std::move(other.strokeBuffer)) {}

    Canvas& operator=(Canvas&& other) noexcept {
        if (this != &other) {
            eraserEnabled = other.eraserEnabled;
            localCamera = other.localCamera;
            brush = other.brush;
            vgCtx = other.vgCtx;
            strokeBuffer = std::move(other.strokeBuffer);
        }
        return *this;
    }

    Camera& getCamera() noexcept { return localCamera; }
    Brush& getBrush() noexcept { return brush; }
    bool& getEraser() noexcept { return eraserEnabled; }

    NVGcontext* getVg() const noexcept { return vgCtx; }

    void draw(float width, float height) {
        
    }
};

}
