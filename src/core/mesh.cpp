#include "mesh.hpp"

#include <cmath>

Mesh make_uv_sphere(unsigned int latSegs, unsigned int lonSegs) {
    Mesh mesh;
    mesh.vertices.reserve((latSegs + 1) * (lonSegs + 1));
    mesh.indices.reserve(latSegs * lonSegs * 6);

    for (unsigned int y = 0; y <= latSegs; ++y) {
        float v = static_cast<float>(y) / static_cast<float>(latSegs);
        float theta = v * static_cast<float>(M_PI);

        for (unsigned int x = 0; x <= lonSegs; ++x) {
            float u = static_cast<float>(x) / static_cast<float>(lonSegs);
            float phi = u * 2.0f * static_cast<float>(M_PI);

            float sx = std::sinf(theta) * std::cosf(phi);
            float sy = std::cosf(theta);
            float sz = std::sinf(theta) * std::sinf(phi);

            Vertex vtx{};
            vtx.x = sx;
            vtx.y = sy;
            vtx.z = sz;
            vtx.nx = sx;
            vtx.ny = sy;
            vtx.nz = sz;
            vtx.r = 1.0f;
            vtx.g = 1.0f;
            vtx.b = 1.0f;
            mesh.vertices.push_back(vtx);
        }
    }

    for (unsigned int y = 0; y < latSegs; ++y) {
        for (unsigned int x = 0; x < lonSegs; ++x) {
            unsigned int i0 = y * (lonSegs + 1) + x;
            unsigned int i1 = i0 + 1;
            unsigned int i2 = i0 + (lonSegs + 1);
            unsigned int i3 = i2 + 1;

            mesh.indices.push_back(i0);
            mesh.indices.push_back(i2);
            mesh.indices.push_back(i1);
            mesh.indices.push_back(i1);
            mesh.indices.push_back(i2);
            mesh.indices.push_back(i3);
        }
    }

    return mesh;
}
