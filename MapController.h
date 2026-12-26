#pragma once
#include "raylib.h"
#include "raymath.h"
#include "Graph.h"
#include "MapViewport.h"
#include "MapPicker.h"
#include "HudRenderer.h" // For UIState
#include <algorithm>
#include <cmath>

class MapController {
public:
    Camera2D camera = {0};
    Rectangle worldBounds = {0, 0, 1220.0f, 900.0f};

    void init(const Graph& graph, const MapBounds& mapBounds, float viewW = 1220.0f, float viewH = 900.0f) {
        viewWidth = viewW;
        viewHeight = viewH;
        resetCamera();
        computeWorldBounds(graph, mapBounds);
    }

    void resetCamera() {
        camera.target = {viewWidth * 0.5f, viewHeight * 0.5f};
        camera.offset = {viewWidth * 0.5f, viewHeight * 0.5f};
        camera.rotation = 0.0f;
        camera.zoom = 1.0f;
    }

    void computeWorldBounds(const Graph& graph, const MapBounds& mapBounds, float pad = 90.0f) {
        if (graph.nodes.empty()) {
            worldBounds = {0.0f, 0.0f, viewWidth, viewHeight};
            return;
        }

        float minX = 1e9f, maxX = -1e9f;
        float minY = 1e9f, maxY = -1e9f;

        for (const auto& [id, node] : graph.nodes) {
            Vector2 p = latLonToScreen(node.lat, node.lon, mapBounds,
                                       static_cast<int>(viewWidth), static_cast<int>(viewHeight));
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y);
            maxY = std::max(maxY, p.y);
        }

        worldBounds = {
            minX - pad,
            minY - pad,
            (maxX - minX) + pad * 2.0f,
            (maxY - minY) + pad * 2.0f
        };
    }

    void applyPanDelta(Vector2 screenDelta) {
        camera.target.x -= screenDelta.x / camera.zoom;
        camera.target.y -= screenDelta.y / camera.zoom;
        clampToBounds();
    }

    // Returns true if start/end nodes changed and route needs recomputing
    template <typename ToggleRoadFn>
    bool updateInput(const Graph& graph, const MapBounds& mapBounds, bool loaded,
                     UIState& ui, ToggleRoadFn&& onToggleRoad) {
        bool routeChanged = false;
        Vector2 mouse = GetMousePosition();
        bool mouseInMap = (mouse.x >= 0.0f && mouse.x < viewWidth && mouse.y >= 0.0f && mouse.y < viewHeight);
        bool overDpad = (mouse.x >= 14.0f && mouse.x <= 126.0f &&
                         mouse.y >= (viewHeight - 114.0f) && mouse.y <= (viewHeight - 38.0f));

        // 1. Cursor-anchored wheel zoom
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f && mouseInMap) {
            Vector2 worldBeforeZoom = GetScreenToWorld2D(mouse, camera);
            camera.offset = mouse;
            camera.target = worldBeforeZoom;
            camera.zoom = Clamp(camera.zoom * std::pow(1.15f, wheel), 0.85f, 6.0f);
        }

        // 2. Left-click drag detection
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            startedOnMap = mouseInMap && !overDpad;
            dragStart = mouse;
            isLeftDragging = false;
        }
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && startedOnMap) {
            if (std::hypot(mouse.x - dragStart.x, mouse.y - dragStart.y) > 5.0f) {
                isLeftDragging = true;
            }
        }

        // 3. Mouse panning (Middle-drag or Left-drag)
        if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) || isLeftDragging) {
            Vector2 delta = GetMouseDelta();
            camera.target.x -= delta.x / camera.zoom;
            camera.target.y -= delta.y / camera.zoom;
        }

        // 4. Keyboard panning (WASD)
        float keyPanSpeed = (400.0f / camera.zoom) * GetFrameTime();
        if (IsKeyDown(KEY_A)) camera.target.x -= keyPanSpeed;
        if (IsKeyDown(KEY_D)) camera.target.x += keyPanSpeed;
        if (IsKeyDown(KEY_W)) camera.target.y -= keyPanSpeed;
        if (IsKeyDown(KEY_S)) camera.target.y += keyPanSpeed;

        // 5. Reset camera
        if (IsKeyPressed(KEY_R)) {
            resetCamera();
        }

        // Enforce scroll limits after all movement/zoom
        clampToBounds();

        // 6. Hover edge detection
        int intW = static_cast<int>(viewWidth);
        int intH = static_cast<int>(viewHeight);
        Vector2 worldMouse = GetScreenToWorld2D(mouse, camera);
        if (mouseInMap && !overDpad && !isLeftDragging && loaded && !graph.nodes.empty()) {
            auto [hU, hV] = MapPicker::findClosestEdge(graph, mapBounds, worldMouse, 10.0f / camera.zoom, intW, intH);
            ui.hoverEdgeFrom = hU;
            ui.hoverEdgeTo = hV;
        } else {
            ui.hoverEdgeFrom = -1;
            ui.hoverEdgeTo = -1;
        }

        // 7. Left-click release (select node or inspect road)
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            if (startedOnMap && !isLeftDragging && mouseInMap && !overDpad) {
                int clickedNodeId = MapPicker::findClosestNode(graph, mapBounds, worldMouse, 15.0f / camera.zoom, intW, intH);
                if (clickedNodeId != -1) {
                    if (ui.selectingStart) {
                        ui.startId = clickedNodeId;
                        ui.selectingStart = false;
                    } else {
                        ui.endId = clickedNodeId;
                        ui.selectingStart = true;
                    }
                    routeChanged = true;
                } else if (ui.hoverEdgeFrom != -1 && ui.hoverEdgeTo != -1) {
                    ui.selEdgeFrom = ui.hoverEdgeFrom;
                    ui.selEdgeTo = ui.hoverEdgeTo;
                }
            }
            isLeftDragging = false;
            startedOnMap = false;
        }

        // 8. Right-click: quick-toggle CLOSED on hovered road
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && mouseInMap && !overDpad &&
            ui.hoverEdgeFrom != -1 && ui.hoverEdgeTo != -1) {
            ui.selEdgeFrom = ui.hoverEdgeFrom;
            ui.selEdgeTo = ui.hoverEdgeTo;
            onToggleRoad();
        }

        return routeChanged;
    }

private:
    float viewWidth = 1220.0f;
    float viewHeight = 900.0f;
    Vector2 dragStart = {0.0f, 0.0f};
    bool isLeftDragging = false;
    bool startedOnMap = false;

    void clampToBounds() {
        // Account for dynamic camera.offset from cursor-anchored zoom
        float leftMargin = camera.offset.x / camera.zoom;
        float rightMargin = (viewWidth - camera.offset.x) / camera.zoom;
        float topMargin = camera.offset.y / camera.zoom;
        float bottomMargin = (viewHeight - camera.offset.y) / camera.zoom;

        float minTargetX = worldBounds.x + leftMargin;
        float maxTargetX = (worldBounds.x + worldBounds.width) - rightMargin;
        float minTargetY = worldBounds.y + topMargin;
        float maxTargetY = (worldBounds.y + worldBounds.height) - bottomMargin;

        if (minTargetX > maxTargetX) {
            float graphCenterX = worldBounds.x + worldBounds.width * 0.5f;
            camera.target.x = graphCenterX + (camera.offset.x - viewWidth * 0.5f) / camera.zoom;
        } else {
            camera.target.x = Clamp(camera.target.x, minTargetX, maxTargetX);
        }

        if (minTargetY > maxTargetY) {
            float graphCenterY = worldBounds.y + worldBounds.height * 0.5f;
            camera.target.y = graphCenterY + (camera.offset.y - viewHeight * 0.5f) / camera.zoom;
        } else {
            camera.target.y = Clamp(camera.target.y, minTargetY, maxTargetY);
        }
    }
};

