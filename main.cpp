#include "raylib.h"
#include "Graph.h"
#include "MapLoader.h"
#include "MapViewport.h"
#include "MapRenderer.h"
#include "HudRenderer.h"
#include "MapController.h"
#include <algorithm>
#include <vector>

void syncReverseEdge(Graph& g, int u, int v, bool closed, double newSpeed) {
    auto it = g.nodes.find(v);
    if (it == g.nodes.end()) return;

    for (auto& rev : it->second.neighbours) {
        if (rev.to == u && !rev.is_one_way) {
            rev.is_closed = closed;
            rev.speed_limit = newSpeed;
        }
    }
}

int main() {
    constexpr int WIN_W = 1600;
    constexpr int WIN_H = 900;
    constexpr int MAP_W = 1220;
    constexpr int SIDEBAR_W = WIN_W - MAP_W;

    InitWindow(WIN_W, WIN_H, "Karachi A* Routing Engine");
    MapRenderer::initFonts();
    SetTargetFPS(60);

    Graph graph;
    bool loaded = MapLoader::loadFromCSV(graph, "nodes.csv", "edges.csv");
    MapBounds bounds = computeBounds(graph.nodes);

    MapController controller;
    controller.init(graph, bounds, static_cast<float>(MAP_W), static_cast<float>(WIN_H));

    UIState ui;
    if (graph.nodes.size() >= 2) {
        std::vector<int> ids;
        for (const auto& [id, _] : graph.nodes) ids.push_back(id);
        std::sort(ids.begin(), ids.end());
        ui.startId = ids.front();
        ui.endId = ids.back();
    }

    std::vector<int> activePath;
    RouteMetrics metrics;

    auto recompute = [&]() {
        if (ui.startId != -1 && ui.endId != -1) {
            activePath = graph.findRoute(ui.startId, ui.endId, ui.fastestMode);
            metrics = calculateMetrics(graph, activePath);
        }
    };
    recompute();

    auto updateSelectedRoad = [&](bool toggleClosed, double speedDelta) {
        if (ui.selEdgeFrom == -1 || ui.selEdgeTo == -1) return;
        for (auto& e : graph.nodes[ui.selEdgeFrom].neighbours) {
            if (e.to == ui.selEdgeTo) {
                if (toggleClosed) e.is_closed = !e.is_closed;
                if (speedDelta != 0.0) e.speed_limit = std::clamp(e.speed_limit + speedDelta, 5.0, 100.0);
                syncReverseEdge(graph, ui.selEdgeFrom, ui.selEdgeTo, e.is_closed, e.speed_limit);
                recompute();
                break;
            }
        }
    };

    while (!WindowShouldClose()) {
        // Global shortcuts
        if (IsKeyPressed(KEY_M)) {
            ui.fastestMode = !ui.fastestMode;
            recompute();
        }
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) {
            updateSelectedRoad(false, IsKeyPressed(KEY_UP) ? 10.0 : -10.0);
        }

        // Map camera, zoom bounds, and mouse picking
        if (controller.updateInput(graph, bounds, loaded, ui, [&]() { updateSelectedRoad(true, 0.0); })) {
            recompute();
        }

        // Render frame
        BeginDrawing();
        ClearBackground(Color{24, 26, 32, 255});

        BeginScissorMode(0, 0, MAP_W, WIN_H);
        BeginMode2D(controller.camera);
            MapRenderer::drawGrid(MAP_W, WIN_H);
            if (loaded && !graph.nodes.empty()) {
                MapRenderer::drawEdges(graph, bounds, ui, controller.camera.zoom, MAP_W, WIN_H);
                MapRenderer::drawActivePath(graph, bounds, activePath, controller.camera.zoom, MAP_W, WIN_H);
                MapRenderer::drawNodes(graph, bounds, ui, controller.camera.zoom, MAP_W, WIN_H);
            }
        EndMode2D();
        EndScissorMode();

        // Corner D-pad pan buttons (automatically clamped to worldBounds)
        Vector2 btnPan = MapRenderer::drawMapPanControls(WIN_H);
        if (btnPan.x != 0.0f || btnPan.y != 0.0f) {
            controller.applyPanDelta({-btnPan.x, -btnPan.y});
        }

        if (!loaded || graph.nodes.empty()) {
            MapRenderer::drawText("Error: Failed to load nodes.csv / edges.csv", 40, 40, 22, RED);
        }

        HUDActions hudActions = HudRenderer::drawSidebarHUD(
            graph, ui, activePath, metrics, controller.camera.zoom, MAP_W, SIDEBAR_W, WIN_H
        );
        if (hudActions.toggleRoadClosed || hudActions.speedDelta != 0.0) {
            updateSelectedRoad(hudActions.toggleRoadClosed, hudActions.speedDelta);
        }

        EndDrawing();
    }

    MapRenderer::unloadFonts();
    CloseWindow();
    return 0;
}
