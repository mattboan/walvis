#include "sphere_visualizer.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

static glm::vec3 hsv_to_rgb(float h, float s, float v) {
    float c = v * s;
    float hp = h / 60.0f;
    float x = c * (1 - std::fabs(std::fmod(hp, 2.0f) - 1));
    float r=0,g=0,b=0;
    if (0.0f <= hp && hp < 1.0f) { r = c; g = x; b = 0; }
    else if (1.0f <= hp && hp < 2.0f) { r = x; g = c; b = 0; }
    else if (2.0f <= hp && hp < 3.0f) { r = 0; g = c; b = x; }
    else if (3.0f <= hp && hp < 4.0f) { r = 0; g = x; b = c; }
    else if (4.0f <= hp && hp < 5.0f) { r = x; g = 0; b = c; }
    else if (5.0f <= hp && hp < 6.0f) { r = c; g = 0; b = x; }
    float m = v - c;
    return glm::vec3(r + m, g + m, b + m);
}

// Member additions
namespace {
    std::string g_sphere_mode = "wireframe";
}

void SphereVisualizer::setMode(const std::string& mode) {
    g_sphere_mode = mode;
}

std::string SphereVisualizer::name() const {
    return "sphere";
}

void SphereVisualizer::initialize(const std::vector<Vertex>& baseVertices,
                                  const std::vector<glm::vec3>& /*coreDirections*/) {
    dispScale_.assign(baseVertices.size(), 1.0f);
    dispVel_.assign(baseVertices.size(), 0.0f);
}

void SphereVisualizer::update(double dtSeconds,
                              const std::vector<float>& coreUsage,
                              const std::vector<Vertex>& baseVertices,
                              const std::vector<glm::vec3>& coreDirections,
                              std::vector<Vertex>& outVertices) {
    const size_t vertCount = baseVertices.size();
    if (dispScale_.size() != vertCount) {
        initialize(baseVertices, coreDirections);
    }

    const float maxDisp = 0.6f;
    const float sigma = 0.25f;
    std::vector<float> targetScale(vertCount, 1.0f);

    const size_t coreCount = std::min(coreUsage.size(), coreDirections.size());
    for (size_t vi = 0; vi < vertCount; ++vi) {
        glm::vec3 n(baseVertices[vi].nx, baseVertices[vi].ny, baseVertices[vi].nz);
        float scale = 1.0f;

        for (size_t ci = 0; ci < coreCount; ++ci) {
            float dot = glm::dot(n, coreDirections[ci]);
            dot = std::clamp(dot, -1.0f, 1.0f);
            float d = 1.0f - dot;
            float w = std::exp(-(d * d) / (2.0f * sigma * sigma));
            scale += maxDisp * coreUsage[ci] * w;
        }

        targetScale[vi] = scale;
    }

    const float k = 8.0f;
    const float c = 2.0f;
    const float dt = static_cast<float>(dtSeconds);

    for (size_t vi = 0; vi < vertCount; ++vi) {
        float a = k * (targetScale[vi] - dispScale_[vi]) - c * dispVel_[vi];
        dispVel_[vi] += a * dt;
        dispScale_[vi] += dispVel_[vi] * dt;
        dispScale_[vi] = std::clamp(dispScale_[vi], 0.1f, 3.0f);
    }

    outVertices.resize(vertCount);
    // prepare core colors for color modes (neon orange luminance map)
    size_t coreDirCount = coreDirections.size();
    bool colorMode = (g_sphere_mode == "wireframe-color" || g_sphere_mode == "solid-colormap");

    for (size_t vi = 0; vi < vertCount; ++vi) {
        outVertices[vi] = baseVertices[vi];
        outVertices[vi].x = baseVertices[vi].x * dispScale_[vi];
        outVertices[vi].y = baseVertices[vi].y * dispScale_[vi];
        outVertices[vi].z = baseVertices[vi].z * dispScale_[vi];

        if (!colorMode) {
            outVertices[vi].r = 1.0f;
            outVertices[vi].g = 1.0f;
            outVertices[vi].b = 1.0f;
        } else {
            glm::vec3 n(baseVertices[vi].nx, baseVertices[vi].ny, baseVertices[vi].nz);
            glm::vec3 accum(0.0f);
            float totalW = 0.0f;
            for (size_t ci = 0; ci < std::min(coreUsage.size(), coreDirCount); ++ci) {
                float dot = glm::dot(n, coreDirections[ci]);
                dot = std::clamp(dot, -1.0f, 1.0f);
                float d = 1.0f - dot;
                float w = std::exp(-(d * d) / (2.0f * sigma * sigma));
                // neon orange base: hue ~ 30deg, very high saturation
                float hue = 30.0f;
                float sat = 0.98f;
                // val: more vibrant baseline at 0% and full brightness at 100%
                float usageVal = (ci < coreUsage.size()) ? coreUsage[ci] : 0.0f;
                float val = 0.45f + 0.55f * usageVal;
                glm::vec3 coreCol = hsv_to_rgb(hue, sat, val);
                // add a glow multiplier at high usage to make 100% "glowey"
                float glowMul = 1.0f + 1.8f * usageVal; // ranges 1.0 .. 2.8
                coreCol *= glowMul;
                accum += coreCol * w;
                totalW += w;
            }
            if (totalW > 1e-6f) accum /= totalW;
            else accum = glm::vec3(1.0f);
            outVertices[vi].r = accum.r;
            outVertices[vi].g = accum.g;
            outVertices[vi].b = accum.b;
        }
    }
}
