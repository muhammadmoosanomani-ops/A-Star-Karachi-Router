#ifndef HUD_WIDGETS_H
#define HUD_WIDGETS_H
#pragma once
#include "raylib.h"
#include "MapRenderer.h"
#include <vector>
#include <string>
#include <sstream>

namespace HudWidgets {

    inline bool drawButton(Rectangle rect, const char* text, Color bg, Color hoverBg, Color textCol, float fontSize = 14.0f) {
        bool hovered = CheckCollisionPointRec(GetMousePosition(), rect);
        DrawRectangleRounded(rect, 0.25f, 4, hovered ? hoverBg : bg);
        DrawRectangleRoundedLinesEx(rect, 0.25f, 4, 1.0f, Color{90, 100, 120, 180});

        Vector2 sz = MeasureTextEx(MapRenderer::boldFont, text, fontSize, 0.8f);
        MapRenderer::drawText(text, rect.x + (rect.width - sz.x) * 0.5f, rect.y + (rect.height - sz.y) * 0.5f, fontSize, textCol, true);
        return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    }

    inline std::vector<std::string> wrapTextLines(const std::string& text, float maxWidth, float fontSize, bool bold = false) {
        std::vector<std::string> lines;
        std::istringstream iss(text);
        std::string word, currentLine;
        Font font = bold ? MapRenderer::boldFont : MapRenderer::uiFont;

        while (iss >> word) {
            std::string candidate = currentLine.empty() ? word : (currentLine + " " + word);
            float width = MeasureTextEx(font, candidate.c_str(), fontSize, 0.8f).x;

            if (!currentLine.empty() && width > maxWidth) {
                lines.push_back(currentLine);
                currentLine = word;
            } else {
                currentLine = candidate;
            }
        }
        if (!currentLine.empty()) lines.push_back(currentLine);
        if (lines.empty()) lines.push_back("");
        return lines;
    }

    // Dynamic 2-column legend anchored relative to sidebarX and sidebarW
    inline void drawRoadLegend(float startY, float sidebarX = 940.0f, float sidebarW = 340.0f) {
        const float pad = 16.0f;
        const float boxX = sidebarX + pad;
        const float boxW = sidebarW - (pad * 2.0f);
        const float col1X = boxX + 14.0f;
        const float col2X = boxX + (boxW * 0.52f);

        Rectangle box = {boxX, startY, boxW, 112.0f};
        DrawRectangleRounded(box, 0.12f, 6, Color{24, 28, 36, 255});
        DrawRectangleRoundedLinesEx(box, 0.12f, 6, 1.0f, Color{55, 62, 75, 255});

        MapRenderer::drawText("ROAD COLOR LEGEND", col1X, startY + 8.0f, 15, GOLD, true);

        struct LegendItem { const char* label; Color col; float x; float y; };
        const LegendItem items[] = {
            {">=60 km/h",  GREEN,   col1X, startY + 34.0f},
            {"31-59 km/h", GRAY,    col2X, startY + 34.0f},
            {"<=30 km/h",  ORANGE,  col1X, startY + 60.0f},
            {"Closed",     RED,     col2X, startY + 60.0f},
            {"Active A*",  SKYBLUE, col1X, startY + 86.0f}
        };

        for (const auto& item : items) {
            DrawLineEx({item.x, item.y + 8.0f}, {item.x + 20.0f, item.y + 8.0f}, 5.0f, item.col);
            MapRenderer::drawText(item.label, item.x + 26.0f, item.y, 16, RAYWHITE);
        }
    }
}

#endif

/*• rawRoadLegend Signature: Added float sidebarX = 940.0f, float sidebarW = 340.0f so it automatically shifts and stretches to fit any window width without breaking existing calls.
• Relative Offsets: Replaced hardcoded 956, 308, 970.0f, and 1118.0f with proportional offsets from sidebarX and sidebarW*/
