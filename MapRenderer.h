#pragma once
#include "raylib.h"
#include "Graph.h"
#include "MapViewport.h"
#include <vector>
#include <algorithm>
#include <cmath>

struct UIState {
    int startId = -1;
    int endId = -1;
    bool selectingStart = true;
    bool fastestMode = true;

    int selEdgeFrom = -1;
    int selEdgeTo = -1;

    int hoverEdgeFrom = -1;
    int hoverEdgeTo = -1;
};

namespace MapRenderer {

    inline Font uiFont = {0};
    inline Font boldFont = {0};

    inline void initFonts() {
        uiFont = LoadFontEx("C:/Windows/Fonts/segoeui.ttf", 36, nullptr, 0);
        boldFont = LoadFontEx("C:/Windows/Fonts/seguisb.ttf", 36, nullptr, 0);
        if (uiFont.texture.id == 0) uiFont = GetFontDefault();
        if (boldFont.texture.id == 0) boldFont = uiFont;
        SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureFilter(boldFont.texture, TEXTURE_FILTER_BILINEAR);
    }

    inline void unloadFonts() {
        if (uiFont.texture.id != GetFontDefault().texture.id) UnloadFont(uiFont);
        if (boldFont.texture.id != uiFont.texture.id && boldFont.texture.id != GetFontDefault().texture.id) UnloadFont(boldFont);
    }

    inline void drawText(const char* text, float x, float y, float size, Color color, bool bold = false) {
        DrawTextEx(bold ? boldFont : uiFont, text, {x, y}, size, 0.8f, color);
    }

    inline void drawGrid(int mapW = 1220, int mapH = 900) {
        const int stepX = 122;
        const int stepY = 100;
        for (int x = -mapW; x <= mapW * 2; x += stepX) DrawLine(x, -mapH, x, mapH * 2, Color{34, 37, 46, 255});
        for (int y = -mapH; y <= mapH * 2; y += stepY) DrawLine(-mapW, y, mapW * 2, y, Color{34, 37, 46, 255});
    }

    inline bool isSameEdge(int u, int v, int targetU, int targetV, bool isOneWay) {
        if (targetU == -1 || targetV == -1) return false;
        return (u == targetU && v == targetV) || (!isOneWay && u == targetV && v == targetU);
    }

    inline void drawEdges(const Graph& graph, const MapBounds& bounds, const UIState& ui,
                          float zoom = 1.0f, int mapW = 1220, int mapH = 900) {
        float invZoom = 1.0f / std::max(zoom, 0.5f);
        float labelFontSize = std::clamp(14.0f * std::pow(invZoom, 0.55f), 6.5f, 14.0f);

        for (const auto& [u, node] : graph.nodes) {
            Vector2 p1 = latLonToScreen(node.lat, node.lon, bounds, mapW, mapH);
            for (const auto& e : node.neighbours) {
                Vector2 p2 = latLonToScreen(graph.nodes.at(e.to).lat, graph.nodes.at(e.to).lon, bounds, mapW, mapH);
                bool isSel = isSameEdge(u, e.to, ui.selEdgeFrom, ui.selEdgeTo, e.is_one_way);
                bool isHov = isSameEdge(u, e.to, ui.hoverEdgeFrom, ui.hoverEdgeTo, e.is_one_way);

                Color col = e.is_closed ? Color{235, 65, 65, 220}
                          : (e.speed_limit >= 60.0 ? Color{65, 195, 125, 220}
                          : (e.speed_limit <= 30.0 ? Color{240, 165, 50, 220} : Color{95, 105, 125, 220}));

                float baseThick = 3.5f * std::pow(invZoom, 0.45f);
                if (isSel) DrawLineEx(p1, p2, baseThick + 5.0f * invZoom, Color{250, 204, 21, 140});
                else if (isHov) DrawLineEx(p1, p2, baseThick + 4.0f * invZoom, Color{148, 163, 184, 130});

                DrawLineEx(p1, p2, isSel ? baseThick * 1.65f : (isHov ? baseThick * 1.4f : baseThick), col);

                if (!e.is_one_way && u > e.to) continue;

                Vector2 mid = {(p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f};
                float padX = 4.0f * std::pow(invZoom, 0.5f), padY = 2.0f * std::pow(invZoom, 0.5f);
                const char* lbl = e.is_closed ? "CLOSED" : TextFormat("%.0f km/h", e.speed_limit);
                Vector2 sz = MeasureTextEx(e.is_closed ? boldFont : uiFont, lbl, labelFontSize, 0.8f);

                Color bg = e.is_closed ? Color{20, 10, 10, 220} : (isSel ? Color{45, 40, 18, 225} : Color{18, 20, 25, 200});
                Color fg = e.is_closed ? RED : (isSel ? GOLD : LIGHTGRAY);
                DrawRectangleRounded({mid.x - sz.x * 0.5f - padX, mid.y - sz.y * 0.5f - padY, sz.x + padX * 2, sz.y + padY * 2}, 0.3f, 4, bg);
                drawText(lbl, mid.x - sz.x * 0.5f, mid.y - sz.y * 0.5f, labelFontSize, fg, e.is_closed || isSel);
            }
        }
    }
         
    inline void drawActivePath(const Graph& graph, const MapBounds& bounds, const std::vector<int>& path,
                               float zoom = 1.0f, int mapW = 1220, int mapH = 900) {
        float thick = 7.5f * std::pow(1.0f / std::max(zoom, 0.5f), 0.45f);
        for (size_t i = 1; i < path.size(); ++i) {
            Vector2 p1 = latLonToScreen(graph.nodes.at(path[i - 1]).lat, graph.nodes.at(path[i - 1]).lon, bounds, mapW, mapH);
            Vector2 p2 = latLonToScreen(graph.nodes.at(path[i]).lat, graph.nodes.at(path[i]).lon, bounds, mapW, mapH);
            DrawLineEx(p1, p2, thick, Color{56, 189, 248, 255});
        }
    }

    inline void drawNodes(const Graph& graph, const MapBounds& bounds, const UIState& ui,
                          float zoom = 1.0f, int mapW = 1220, int mapH = 900) {
        float scale = std::pow(1.0f / std::max(zoom, 0.5f), 0.55f);
        for (const auto& [id, node] : graph.nodes) {
            Vector2 pos = latLonToScreen(node.lat, node.lon, bounds, mapW, mapH);
            Color fill = (id == ui.startId) ? GREEN : ((id == ui.endId) ? RED : RAYWHITE);
            float r = ((id == ui.startId || id == ui.endId) ? 11.0f : 7.5f) * scale;

            DrawCircleV(pos, r, fill);
            DrawCircleLines(static_cast<int>(pos.x), static_cast<int>(pos.y), r + 1.5f * scale, BLACK);

            const char* label = node.name.c_str();
            float fontSize = std::clamp(18.0f * scale, 8.5f, 18.0f);
            Vector2 sz = MeasureTextEx(boldFont, label, fontSize, 0.8f);
            float off = 13.0f * scale;
            float px = 5.0f * scale, py = 2.0f * scale;

            float lx = pos.x + off;
            float ly = pos.y - sz.y * 0.5f;

            // Flip to left side whenever the label pill would extend past the right map edge
            if (lx + sz.x + px > static_cast<float>(mapW - 12)) {
                lx = pos.x - sz.x - off;
            }

            DrawRectangleRounded({lx - px, ly - py, sz.x + px * 2, sz.y + py * 2}, 0.25f, 4, Color{15, 17, 22, 210});
            drawText(label, lx, ly, fontSize, RAYWHITE, true);
        }
    }


    inline Vector2 drawMapPanControls(int mapH = 900) {
        Vector2 panDelta = {0.0f, 0.0f};
        float speed = 360.0f * GetFrameTime();
        Vector2 mouse = GetMousePosition();

        auto holdBtn = [&](Rectangle r, const char* lbl) -> bool {
            bool hov = CheckCollisionPointRec(mouse, r);
            bool active = hov && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
            DrawRectangleRounded(r, 0.25f, 4, active ? SKYBLUE : (hov ? Color{55, 65, 82, 235} : Color{24, 28, 36, 220}));
            DrawRectangleRoundedLinesEx(r, 0.25f, 4, 1.0f, Color{90, 105, 130, 200});
            Vector2 sz = MeasureTextEx(boldFont, lbl, 16.0f, 0.8f);
            drawText(lbl, r.x + (r.width - sz.x) * 0.5f, r.y + (r.height - sz.y) * 0.5f, 16.0f, active ? BLACK : RAYWHITE, true);
            return active;
        };

        // D-Pad dynamically anchored to the bottom-left of the map canvas
        float topY = static_cast<float>(mapH - 110);
        float botY = static_cast<float>(mapH - 74);

        if (holdBtn({54, topY, 32, 32}, "^")) panDelta.y -= speed;
        if (holdBtn({18, botY, 32, 32}, "<")) panDelta.x -= speed;
        if (holdBtn({54, botY, 32, 32}, "v")) panDelta.y += speed;
        if (holdBtn({90, botY, 32, 32}, ">")) panDelta.x += speed;

        return panDelta;
    }

}
