#pragma once

#include <vector>

struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
};
