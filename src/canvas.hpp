#pragma once

#include <glad/glad.h>
#include <logc/log.h>

#include <glm/glm.hpp>

#define NANOVG_GL3
#include <imgui/imgui.h>
#include <nanovg/nanovg.h>
#include <nanovg/nanovg_gl.h>

#include <cmath>
#include <stdexcept>
#include <vector>

#include "input.hpp"

namespace {
float _distanceToSegment(glm::vec2 p, glm::vec2 a, glm::vec2 b) {
    const glm::vec2 ab = b - a;
    const float lenSq = glm::dot(ab, ab);
    if (lenSq <= 1e-6f) {
        return glm::distance(p, a);
    }
    const float t = glm::clamp(glm::dot(p - a, ab) / lenSq, 0.f, 1.f);
    return glm::distance(p, a + ab * t);
}
}  // namespace

namespace oc {

class Canvas {
public:
    struct Camera {
        glm::vec2 pos = {0.f, 0.f};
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
        glm::vec2 min, max;
    };

private:
    bool eraserEnabled = false;
    Camera camera;
    Brush brush;

    float width = 0.f, height = 0.f;

    NVGcontext* vgCtx = nullptr;

    std::vector<Stroke> strokeBuffer;
    std::vector<glm::vec2> activePos;
    glm::vec2 lastMousePos = {};
    std::uint16_t nextStrokeId = 0;

public:
    glm::vec2 worldToScreen(glm::vec2 worldPos) {
        return (worldPos - camera.pos) * camera.zoom +
               glm::vec2(width * 0.5, height * 0.5);
    }

    glm::vec2 screenToWorld(glm::vec2 screenPos) {
        return (screenPos - glm::vec2(width * 0.5, height * 0.5)) /
                   camera.zoom +
               camera.pos;
    }

    explicit Canvas(NVGcontext* vg) : vgCtx(vg) {
        if (!vg) {
            log_fatal("Canvas: null NanoVG context");
            throw std::invalid_argument(
                "Canvas requires a valid NanoVG context");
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
          activePos(std::move(other.activePos)),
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
            activePos = std::move(other.activePos);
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

        constexpr float zoomStep = 1.1f;
        constexpr float minZoom = 0.1f;
        constexpr float maxZoom = 20.f;

        const glm::vec2 center(width * 0.5f, height * 0.5f);

        if (mouse.wheel.y != 0.f && !ImGui::GetIO().WantCaptureMouse) {
            const glm::vec2 worldBefore = screenToWorld(mouse.pos);

            const float factor = std::pow(zoomStep, mouse.wheel.y);
            const float newZoom =
                glm::clamp(camera.zoom * factor, minZoom, maxZoom);

            if (newZoom != camera.zoom) {
                camera.zoom = newZoom;
                camera.pos = worldBefore - (mouse.pos - center) / camera.zoom;
            }
        }

        if (mouse.isMiddleDown) {
            camera.pos -= mouse.delta / camera.zoom;
        }

        if (input->wasPressed(input->bindings.eraser)) {
            eraserEnabled = !eraserEnabled;
        }

        if (eraserEnabled) {
            if (mouse.isLeftDown && !ImGui::GetIO().WantCaptureMouse) {
                const glm::vec2 worldMouse = screenToWorld(mouse.pos);

                for (std::size_t i = strokeBuffer.size(); i-- > 0;) {
                    const Stroke& stroke = strokeBuffer[i];
                    const float hitRadius =
                        (brush.size / camera.zoom) + stroke.brush.size * 0.5f;

                    if (worldMouse.x < stroke.min.x - hitRadius ||
                        worldMouse.x > stroke.max.x + hitRadius ||
                        worldMouse.y < stroke.min.y - hitRadius ||
                        worldMouse.y > stroke.max.y + hitRadius) {
                        continue;
                    }

                    bool hit = false;
                    if (stroke.positions.size() == 1) {
                        hit = glm::distance(worldMouse,
                                            stroke.positions.front()) <=
                              hitRadius;
                    } else {
                        for (std::size_t k = 1;
                             k < stroke.positions.size() && !hit; ++k) {
                            hit = _distanceToSegment(
                                      worldMouse, stroke.positions[k - 1],
                                      stroke.positions[k]) <= hitRadius;
                        }
                    }

                    if (hit) {
                        strokeBuffer.erase(strokeBuffer.begin() + i);
                    }
                }
            }
        } else if (!ImGui::GetIO().WantCaptureMouse) {
            if (mouse.wasLeftDown) {
                lastMousePos = mouse.pos;
                activePos.clear();
                activePos.push_back(screenToWorld(mouse.pos));
            } else if (mouse.isLeftDown && !activePos.empty()) {
                if (glm::distance(mouse.pos, lastMousePos) >=
                    1.f) { /* for smoothness */
                    activePos.push_back(screenToWorld(mouse.pos));
                    lastMousePos = mouse.pos;
                }
            }

            if (mouse.wasLeftUp) {
                if (!activePos.empty()) {
                    glm::vec2 mn = activePos.front();
                    glm::vec2 mx = activePos.front();

                    for (const glm::vec2& pos : activePos) {
                        mn = glm::min(mn, pos);
                        mx = glm::max(mx, pos);
                    }

                    strokeBuffer.push_back(
                        Stroke{nextStrokeId++, brush, activePos, mn, mx});
                }
                activePos.clear();
            }
        }
    }

    void draw() {
        if (!vgCtx) {
            return;
        }

        nvgSave(vgCtx);

        nvgTranslate(vgCtx, width * 0.5f, height * 0.5f);
        nvgScale(vgCtx, camera.zoom, camera.zoom);
        nvgTranslate(vgCtx, -camera.pos.x, -camera.pos.y);

        nvgLineCap(vgCtx, NVG_ROUND);
        nvgLineJoin(vgCtx, NVG_ROUND);

        auto drawPath = [this](const std::vector<glm::vec2>& points,
                               const Brush& usedBrush) {
            if (points.empty()) {
                return;
            }

            if (points.size() == 1) {
                nvgBeginPath(vgCtx);
                nvgCircle(vgCtx, points[0].x, points[0].y,
                          usedBrush.size * 0.5f);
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

        drawPath(activePos, brush);

        nvgRestore(vgCtx);
    }
};

}  // namespace oc
