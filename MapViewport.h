#pragma once
#include "raylib.h"
#include "Graph.h"
#include <algorithm>
#include <unordered_map>
#include <vector>

struct MapBounds {
    double minLat, maxLat, minLon, maxLon;
};

struct RouteMetrics {
    double totalDistKm = 0.0;
    double totalTimeMins = 0.0;
};

inline MapBounds computeBounds(const std::unordered_map<int, NODE>& nodes){
    if (nodes.empty()) return {24.85, 24.98, 67.03, 67.18};

    MapBounds b{90.0, -90.0, 180.0, -180.0};

    for (const auto& [id, node] : nodes) {
        b.minLat = std::min(b.minLat, node.lat);
        b.maxLat = std::max(b.maxLat, node.lat);
        b.minLon = std::min(b.minLon, node.lon);
        b.maxLon = std::max(b.maxLon, node.lon);
    }

    double padLat = std::max(0.004, (b.maxLat - b.minLat) * 0.18);
    double padLon = std::max(0.004, (b.maxLon - b.minLon) * 0.18);
    b.minLat -= padLat;
    b.maxLat += padLat;
    b.minLon -= padLon;
    b.maxLon += padLon;
    return b;
}

inline Vector2 latLonToScreen(double lat, double lon, const MapBounds& b, int mapW = 1220, int mapH = 900) {
    float xRatio = static_cast<float>((lon - b.minLon) / (b.maxLon - b.minLon));
    float yRatio = static_cast<float>((lat - b.minLat) / (b.maxLat - b.minLat));
    return {xRatio * mapW, (1.0f - yRatio) * mapH};
}

inline RouteMetrics calculateMetrics(const Graph& g, const std::vector<int>& path) {
    RouteMetrics m;

    for (size_t i = 1; i < path.size(); ++i) {
        int u = path[i - 1];
        int v = path[i];
        const EDGE* bestEdge = nullptr;
        for (const auto& e : g.getNeighbours(u)) {
            if (e.to == v && !e.is_closed) {
                if (!bestEdge || e.get_travel_time() < bestEdge->get_travel_time()) {
                    bestEdge = &e;
                }
            }
        }
        if (bestEdge) {
            m.totalDistKm += bestEdge->distance;
            m.totalTimeMins += bestEdge->get_travel_time() * 60.0;
        }
    }
    return m;
}
