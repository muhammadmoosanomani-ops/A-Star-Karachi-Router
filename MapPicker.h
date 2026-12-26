#pragma once
#include "raylib.h"
#include "Graph.h"
#include "MapViewport.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace MapPicker {

inline float distPointToSegment(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = {b.x - a.x, b.y - a.y};
    Vector2 ap = {p.x - a.x, p.y - a.y};
    float lenSq = ab.x * ab.x + ab.y * ab.y;
    if (lenSq <= 1e-6f) return std::hypot(ap.x, ap.y);

    float t = std::clamp((ap.x * ab.x + ap.y * ab.y) / lenSq, 0.0f, 1.0f);
    Vector2 closest = {a.x + t * ab.x, a.y + t * ab.y};
    return std::hypot(p.x - closest.x, p.y - closest.y);
}

inline std::pair<int, int> findClosestEdge(const Graph& graph, const MapBounds& bounds,
                                           Vector2 worldMouse, float maxWorldDist,
                                           int mapW = 1220, int mapH = 900) {
    int bestU = -1, bestV = -1;
    float bestDist = maxWorldDist;

    for (const auto& [u, node] : graph.nodes) {
        Vector2 p1 = latLonToScreen(node.lat, node.lon, bounds, mapW, mapH);
        for (const auto& e : node.neighbours) {
            auto itTo = graph.nodes.find(e.to);
            if (itTo == graph.nodes.end()) continue;
            Vector2 p2 = latLonToScreen(itTo->second.lat, itTo->second.lon, bounds, mapW, mapH);

            float d = distPointToSegment(worldMouse, p1, p2);
            if (d < bestDist) {
                bestDist = d;
                bestU = u;
                bestV = e.to;
            }
        }
    }
    return {bestU, bestV};
}

inline int findClosestNode(const Graph& graph, const MapBounds& bounds,
                           Vector2 worldMouse, float maxWorldDist,
                           int mapW = 1220, int mapH = 900) {
    int clickedNodeId = -1;
    float bestDist = maxWorldDist;

    for (const auto& [id, node] : graph.nodes) {
        Vector2 pos = latLonToScreen(node.lat, node.lon, bounds, mapW, mapH);
        float d = std::hypot(worldMouse.x - pos.x, worldMouse.y - pos.y);
        if (d < bestDist) {
            bestDist = d;
            clickedNodeId = id;
        }
    }
    return clickedNodeId;
}

} // namespace MapPicker
