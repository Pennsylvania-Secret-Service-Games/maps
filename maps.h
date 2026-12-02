#pragma once
#include "utils.h"
#include <raylib.h>
#include <raymath.h>

constexpr int MAP_SIZE = 50;

struct Point {
    int x = 0;
    int y = 0;
    inline Point() {}
    explicit inline Point(int in_x, int in_y) {
        x = in_x;
        y = in_y;
    }
    explicit inline operator Vector2() const {
        return Vector2{(float)x, (float)y};
    }
    inline bool operator==(const Point &rhs) const {
        return x == rhs.x && y == rhs.y;
    }

    inline bool operator<(const Point &rhs) const {
        if (x < rhs.x) {
            return true;
        } else if (y < rhs.y) {
            return true;
        }
        return false;
    }

    inline bool operator>(const Point &rhs) const {
        if (x > rhs.x) {
            return true;
        } else if (y > rhs.y) {
            return true;
        }
        return false;
    }

    inline bool operator<=(const Point &rhs) const {
        return (*this) < (rhs) || (*this) == (rhs);
    }

    inline bool operator>=(const Point &rhs) const {
        return (*this) > (rhs) || (*this) == (rhs);
    }

    inline bool operator!=(const Point &rhs) const { return !((*this) == rhs); }
    inline Point operator+(const Point &rhs) const {
        return Point{x + rhs.x, y + rhs.y};
    }
    inline Point operator-(const Point &rhs) const {
        return Point{x - rhs.x, y - rhs.y};
    }
};

class Edge {
    Point start;
    Point end;

  public:
    inline bool operator==(const Edge &e) const {
        return (e.start == start && e.end == end);
    }

    inline bool operator<(const Edge &e) const {
        if (start < e.start) {
            return true;
        } else if (end < e.end) {
            return true;
        } else {
            return false;
        }
    }

    inline bool operator>(const Edge &e) const {
        if (start > e.start) {
            return true;
        } else if (end > e.end) {
            return true;
        } else {
            return false;
        }
    }

    inline bool operator<=(const Edge &rhs) const {
        return (*this) < (rhs) || (*this) == (rhs);
    }

    inline bool operator>=(const Edge &rhs) const {
        return (*this) > (rhs) || (*this) == (rhs);
    }

    inline bool operator!=(const Edge &rhs) const { return !((*this) == rhs); }

    explicit inline Edge(Point p1, Point p2) {
        if (p1 < p2) {
            start = p1;
            end = p2;
        } else {
            end = p1;
            start = p2;
        }
    }

    inline Edge() {}

    inline Point get_start() const { return start; }

    inline Point get_end() const { return end; }

    inline float distance(Point point) const {
        const Vector2 s = (Vector2)start;
        const Vector2 e = (Vector2)end;
        const Vector2 p = (Vector2)point;
        const float length = Vector2DistanceSqr(s, e);
        if (length == 0.0)
            return Vector2Distance(s, p);
        const float t = std::max(
            0.f, std::min(1.f, Vector2DotProduct(p - s, e - s) / length));
        const Vector2 projection = s + (e - s) * t;
        return Vector2Distance(p, projection);
    }
};

enum class EdgeType {
    Offmap,
    Empty,
    Wall,
    Door,
    Window,
};

class Map {
    unordered_set<Edge, DefaultHasher<Edge>> walls;
    unordered_set<Edge, DefaultHasher<Edge>> doors;
    unordered_set<Edge, DefaultHasher<Edge>> windows;
    int map_min_x = 0;
    int map_min_y = 0;
    int map_height = MAP_SIZE;
    int map_width = MAP_SIZE;

  public:
    Map();
    bool is_valid_point(Point p);
    EdgeType get_edge_type(Edge edge);
    void set_edge_type(Edge edge, EdgeType edge_type);
};

enum class EditorMode { Walls, Doors, Windows };

class Editor {
    EditorMode mode;
    unique_ptr<Map> map;
    int tile_size = 20;
    string output_name;

  public:
    void on_update();
    void on_render();
    bool should_quit();
    void export_image();
    vector<Edge> get_neighboring_edges_from_mouse_pos(int mouse_x, int mouse_y);
};