#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "../core/types.hpp"

class IVisualizer {
public:
    virtual ~IVisualizer() = default;

    virtual std::string name() const = 0;

    virtual void initialize(const std::vector<Vertex>& baseVertices,
                            const std::vector<glm::vec3>& coreDirections) = 0;

    // Writes updated vertices into outVertices.
    virtual void update(double dtSeconds,
                        const std::vector<float>& coreUsage,
                        const std::vector<Vertex>& baseVertices,
                        const std::vector<glm::vec3>& coreDirections,
                        std::vector<Vertex>& outVertices) = 0;
};
