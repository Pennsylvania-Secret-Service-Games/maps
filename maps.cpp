#include "maps.h"

Map::Map() {}

EdgeType Map::get_edge_type(Edge edge) {
    if (!is_valid_point(edge.get_start()) || !is_valid_point(edge.get_end())) {
        return EdgeType::Offmap;
    }
    if (set_contains(walls, edge)) {
        return EdgeType::Wall;
    }
    if (set_contains(doors, edge)) {
        return EdgeType::Door;
    }
    if (set_contains(windows, edge)) {
        return EdgeType::Window;
    }
    return EdgeType::Empty;
}

void Map::set_edge_type(Edge edge, EdgeType edge_type) {
    if (!is_valid_point(edge.get_start()) || !is_valid_point(edge.get_end())) {
        return;
    }
    walls.erase(edge);
    doors.erase(edge);
    windows.erase(edge);
    switch (edge_type) {
    case EdgeType::Offmap: {
        break;
    }
    case EdgeType::Empty: {
        break;
    }
    case EdgeType::Wall: {
        walls.insert(edge);
        break;
    }
    case EdgeType::Door: {
        doors.insert(edge);
        break;
    }
    case EdgeType::Window: {
        windows.insert(edge);
        break;
    }
    }
}

bool Map::is_valid_point(Point p) {
    bool l = (p.x >= map_min_x && p.y >= map_min_y);
    bool r = (p.x < map_min_x + map_width && p.y < map_min_y + map_height);
    return l && r;
}
