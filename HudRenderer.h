#pragma once
#include "HudWidgets.h"

struct HUDActions {
    bool toggleRoadClosed = false;
    double speedDelta = 0.0;
};

namespace HudRenderer {

    inline HUDActions drawSidebarHUD(const Graph& graph, const UIState& ui, const std::vector<int>& activePath,
                                     const RouteMetrics& metrics, float zoom,
                                     int sidebarX = 1220, int sidebarW = 380, int winH = 900) {
        HUDActions actions;

        const float sx = static_cast<float>(sidebarX);
        const float sw = static_cast<float>(sidebarW);
        const float padX = sx + 20.0f;
        const float innerW = sw - 40.0f;

        DrawRectangle(sidebarX, 0, sidebarW, winH, Color{18, 20, 25, 255});
        DrawLine(sidebarX, 0, sidebarX, winH, DARKGRAY);

        MapRenderer::drawText("KARACHI A* ENGINE", padX, 16, 25, SKYBLUE, true);
        MapRenderer::drawText(ui.fastestMode ? "Mode: FASTEST (Time) [M]" : "Mode: SHORTEST (Dist) [M]", padX, 48, 17, GOLD, true);
        MapRenderer::drawText(ui.selectingStart ? "Next Left-Click: Set START" : "Next Left-Click: Set DEST",
                              padX, 76, 16, ui.selectingStart ? GREEN : ORANGE, true);
        MapRenderer::drawText(TextFormat("Wheel: Zoom (%.1fx) | Mid-Drag: Pan | [R] Reset", zoom), padX, 98, 14, LIGHTGRAY);
        MapRenderer::drawText("Click Road: Inspect | Right-Click: Close", padX, 118, 14, LIGHTGRAY);
        DrawLine(static_cast<int>(padX), 142, sidebarX + sidebarW - 20, 142, DARKGRAY);

        float cursorY = 150.0f;

        if (ui.startId != -1 && graph.nodes.count(ui.startId)) {
            std::string startText = "Start: " + graph.nodes.at(ui.startId).name;
            for (const auto& line : HudWidgets::wrapTextLines(startText, innerW, 17.0f, true)) {
                MapRenderer::drawText(line.c_str(), padX, cursorY, 17, GREEN, true);
                cursorY += 21.0f;
            }
            cursorY += 3.0f;
        }
        if (ui.endId != -1 && graph.nodes.count(ui.endId)) {
            std::string destText = "Dest:  " + graph.nodes.at(ui.endId).name;
            for (const auto& line : HudWidgets::wrapTextLines(destText, innerW, 17.0f, true)) {
                MapRenderer::drawText(line.c_str(), padX, cursorY, 17, RED, true);
                cursorY += 21.0f;
            }
            cursorY += 3.0f;
        }

        cursorY += 4.0f;

        const EDGE* selEdge = nullptr;
        if (ui.selEdgeFrom != -1 && ui.selEdgeTo != -1 && graph.nodes.count(ui.selEdgeFrom)) {
            for (const auto& e : graph.nodes.at(ui.selEdgeFrom).neighbours) {
                if (e.to == ui.selEdgeTo) { selEdge = &e; break; }
            }
        }

        bool hasSelection = (selEdge && graph.nodes.count(ui.selEdgeFrom) && graph.nodes.count(ui.selEdgeTo));
        std::vector<std::string> roadLines;
        float extraHeight = 0.0f;
        const float lineHeight = 19.0f;
        const float cardX = sx + 16.0f;
        const float cardW = sw - 32.0f;
        const float cardInnerX = cardX + 12.0f;
        const float innerMaxWidth = cardW - 24.0f;

        if (hasSelection) {
            const std::string& fromName = graph.nodes.at(ui.selEdgeFrom).name;
            const std::string& toName   = graph.nodes.at(ui.selEdgeTo).name;
            const char* arrow = selEdge->is_one_way ? "->" : "<->";
            std::string fullRoadTitle = fromName + " " + arrow + " " + toName;

            roadLines = HudWidgets::wrapTextLines(fullRoadTitle, innerMaxWidth, 15.0f, true);
            if (roadLines.size() > 1) {
                extraHeight = static_cast<float>(roadLines.size() - 1) * lineHeight;
            }
        }

        // Selected-Road HUD Inspector Card
        float cardY = cursorY;
        float cardHeight = 114.0f + extraHeight;
        Rectangle card = {cardX, cardY, cardW, cardHeight};
        DrawRectangleRounded(card, 0.12f, 6, Color{26, 30, 38, 255});
        DrawRectangleRoundedLinesEx(card, 0.12f, 6, 1.2f,
                                    hasSelection ? Color{250, 204, 21, 180} : Color{55, 62, 75, 255});

        if (hasSelection) {
            MapRenderer::drawText("SELECTED ROAD INSPECTOR", cardInnerX, cardY + 8.0f, 13, GOLD, true);

            for (size_t i = 0; i < roadLines.size(); ++i) {
                MapRenderer::drawText(roadLines[i].c_str(), cardInnerX, cardY + 26.0f + static_cast<float>(i) * lineHeight, 15, RAYWHITE, true);
            }

            const char* statusStr = selEdge->is_closed
                ? TextFormat("CLOSED | %.2f km", selEdge->distance)
                : TextFormat("OPEN | %.0f km/h | %.2f km", selEdge->speed_limit, selEdge->distance);
            MapRenderer::drawText(statusStr, cardInnerX, cardY + 48.0f + extraHeight, 14, selEdge->is_closed ? RED : SKYBLUE);

            float btnY = cardY + 74.0f + extraHeight;
            float btnGap = 8.0f;
            float speedBtnW = 84.0f;
            float toggleBtnW = innerMaxWidth - (speedBtnW * 2.0f) - (btnGap * 2.0f);

            if (HudWidgets::drawButton({cardInnerX, btnY, toggleBtnW, 30},
                           selEdge->is_closed ? "REOPEN ROAD" : "CLOSE ROAD",
                           selEdge->is_closed ? Color{34, 139, 75, 255} : Color{185, 45, 45, 255},
                           selEdge->is_closed ? Color{45, 175, 95, 255} : Color{220, 60, 60, 255},
                           RAYWHITE)) {
                actions.toggleRoadClosed = true;
            }
            if (HudWidgets::drawButton({cardInnerX + toggleBtnW + btnGap, btnY, speedBtnW, 30}, "-10 km/h", Color{42, 48, 60, 255}, Color{65, 75, 95, 255}, RAYWHITE))
                actions.speedDelta = -10.0;
            if (HudWidgets::drawButton({cardInnerX + toggleBtnW + speedBtnW + (btnGap * 2.0f), btnY, speedBtnW, 30}, "+10 km/h", Color{42, 48, 60, 255}, Color{65, 75, 95, 255}, RAYWHITE))
                actions.speedDelta = 10.0;
        } else {
            MapRenderer::drawText("SELECTED ROAD INSPECTOR", cardInnerX, cardY + 10.0f, 13, GRAY, true);
            MapRenderer::drawText("Click any road segment on the map", cardInnerX, cardY + 38.0f, 15, LIGHTGRAY);
            MapRenderer::drawText("to inspect, close/open, or tune speed.", cardInnerX, cardY + 60.0f, 14, GRAY);
        }

        cursorY = cardY + cardHeight + 16.0f;

        // Route Metrics & Turn-by-Turn
        if (!activePath.empty()) {
            MapRenderer::drawText(TextFormat("Distance: %.2f km", metrics.totalDistKm), padX, cursorY, 20, RAYWHITE, true);
            MapRenderer::drawText(TextFormat("Est. ETA: %.2f mins", metrics.totalTimeMins), padX, cursorY + 26.0f, 20, SKYBLUE, true);
            MapRenderer::drawText("Turn-by-Turn Route:", padX, cursorY + 62.0f, 18, GOLD, true);

            float stepY = cursorY + 90.0f;
            float legendY = static_cast<float>(winH - 124); // 776.0f at 900px height
            float maxStepY = legendY - 24.0f;               // 752.0f cutoff

            for (size_t i = 0; i < activePath.size(); ++i) {
                if (stepY > maxStepY) break;
                MapRenderer::drawText(TextFormat("%d. %s", static_cast<int>(i + 1), graph.nodes.at(activePath[i]).name.c_str()),
                                      padX, stepY, 16, LIGHTGRAY);
                stepY += 22.0f;
            }
        } else {
            MapRenderer::drawText("NO VALID ROUTE FOUND!", padX, cursorY + 6.0f, 19, RED, true);
            MapRenderer::drawText("(All paths blocked/closed)", padX, cursorY + 32.0f, 16, GRAY);
        }

        // Docked cleanly at bottom (Y = 776, bottom at 888px with 12px margin)
        HudWidgets::drawRoadLegend(static_cast<float>(winH - 124), sx, sw);

        return actions;
    }
}

