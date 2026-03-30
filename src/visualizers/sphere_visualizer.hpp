#pragma once

#include "visualizer.hpp"

class SphereVisualizer final : public IVisualizer {
public:
    std::string name() const override;
    void setMode(const std::string& mode);

    void initialize(const std::vector<Vertex>& baseVertices,
                    const std::vector<glm::vec3>& coreDirections) override;

    void update(double dtSeconds,
                const std::vector<float>& coreUsage,
                const std::vector<Vertex>& baseVertices,
                const std::vector<glm::vec3>& coreDirections,
                std::vector<Vertex>& outVertices) override;

private:
    std::vector<float> dispScale_;
    std::vector<float> dispVel_;
};
