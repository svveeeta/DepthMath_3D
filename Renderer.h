#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "Mesh.h"
#include "Lighting.h"

struct Image
{
    int width;
    int height;

    std::vector<glm::vec3> pixels;
    std::vector<float> depthBuffer;
};

class Renderer
{
public:
    Renderer(int width, int height);

    Image render(
        const Mesh& mesh,
        const LightingSettings& lighting
    );

private:
    int width;
    int height;
    glm::vec2 project(const glm::vec3& position) const;

    bool insideTriangle(
        const glm::vec2& p,
        const glm::vec2& a,
        const glm::vec2& b,
        const glm::vec2& c,
        glm::vec3& weights
    ) const;
};
