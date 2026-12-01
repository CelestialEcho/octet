#pragma once

#include <logc/log.h>
#include <glm/glm.hpp>
#include <glad/glad.h>

#define NANOVG_GL3
#include <nanovg/nanovg.h>
#include <nanovg/nanovg_gl.h>

#include <stdexcept>
#include <vector>

#include "input.hpp"

namespace oc {

class Canvas {
public:
    struct Camera {
        glm::vec2 pos = { 0, 0 };
        float zoom = 1.f;
    };

    struct Brush {
        NVGcolor color = nvgRGBA(0, 0, 0, 255);
        int size = 4;
    };

    struct Stroke {
        glm::uint16 id;
        Brush brush;
        std::vector<glm::vec2> positions;
    };

private:
    bool eraserEnabled = false;
    Camera camera;
    Brush brush;

    float width = 0.f, height = 0.f;

    NVGcontext* vgCtx = nullptr;

    std::vector<Stroke> strokeBuffer;
    std::vector<glm::vec2> activePositions;
    glm::vec2 lastMousePos = {};
    std::uint16_t nextStrokeId = 0;

public:
    glm::vec2 worldToScreen(glm::vec2 worldPos) {
        return (worldPos - camera.pos) * camera.zoom + glm::vec2(width * 0.5, height * 0.5);
    }

    glm::vec2 screenToWorld(glm::vec2 screenPos) {
        return (screenPos - glm::vec2(width * 0.5, height * 0.5)) / camera.zoom + camera.pos;
    }

    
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
          camera(other.camera),
          brush(other.brush),
          width(other.width), 
          height(other.height),
          vgCtx(other.vgCtx),
          strokeBuffer(std::move(other.strokeBuffer)),
          activePositions(std::move(other.activePositions)),
          lastMousePos(other.lastMousePos),
          nextStrokeId(other.nextStrokeId) {}

    Canvas& operator=(Canvas&& other) noexcept {
        if (this != &other) {
            eraserEnabled = other.eraserEnabled;
            camera = other.camera;
            brush = other.brush;
            vgCtx = other.vgCtx;
            width = other.width;
            height = other.height;
            strokeBuffer = std::move(other.strokeBuffer);
            activePositions = std::move(other.activePositions);
            lastMousePos = other.lastMousePos;
            nextStrokeId = other.nextStrokeId;
        }
        return *this;
    }

    Camera& getCamera() noexcept { return camera; }
    Brush& getBrush() noexcept { return brush; }
    bool& getEraser() noexcept { return eraserEnabled; }

    NVGcontext* getVg() const noexcept { return vgCtx; }

    void update(Input* input, float width, float height) {
        this->width = width;
        this->height = height;

        const Input::Mouse mouse = input->getMouse();        

        if (mouse.isMiddleDown) {
            camera.pos -= mouse.delta / camera.zoom;
        }

        if (mouse.wasLeftDown) {
            lastMousePos = mouse.pos;
            activePositions.clear();
            activePositions.push_back(screenToWorld(mouse.pos));
        }
        else if (mouse.isLeftDown && !activePositions.empty()) {
            if (glm::distance(mouse.pos, lastMousePos) >= 0.5f ) { /* for smoothness */
                activePositions.push_back(screenToWorld(mouse.pos));
                lastMousePos = mouse.pos;
            }
        }

        if (mouse.wasLeftUp) {
            if (!activePositions.empty()) {
                strokeBuffer.push_back(Stroke{ nextStrokeId++, brush, activePositions });
            }
            activePositions.clear();
        }
    }

    void draw() {
        if (!vgCtx) { return; }
    
        nvgSave(vgCtx);
    
        nvgTranslate(vgCtx, width * 0.5f, height * 0.5f);
        nvgScale(vgCtx, camera.zoom, camera.zoom);
        nvgTranslate(vgCtx, -camera.pos.x, -camera.pos.y);
    
        nvgLineCap(vgCtx, NVG_ROUND);
        nvgLineJoin(vgCtx, NVG_ROUND);

    
        auto drawPath = [this](const std::vector<glm::vec2>& points, const Brush& usedBrush) {
            if (points.empty()) {
                return;
            }
    
            if (points.size() == 1) {
                nvgBeginPath(vgCtx);
                nvgCircle(vgCtx, points[0].x, points[0].y, usedBrush.size * 0.5f);
                nvgFillColor(vgCtx, usedBrush.color);
                nvgFill(vgCtx);
                return;
            }
    
            nvgBeginPath(vgCtx);
            nvgMoveTo(vgCtx, points[0].x, points[0].y);
            for (std::size_t i = 1; i < points.size(); ++i) {
                nvgLineTo(vgCtx, points[i].x, points[i].y);
            }
            nvgStrokeWidth(vgCtx, static_cast<float>(usedBrush.size));
            nvgStrokeColor(vgCtx, usedBrush.color);
            nvgStroke(vgCtx);
        };

        for (const Stroke& stroke : strokeBuffer) {
            drawPath(stroke.positions, stroke.brush);
        }
    
        drawPath(activePositions, brush);
    
        nvgRestore(vgCtx);
    }
};

}
