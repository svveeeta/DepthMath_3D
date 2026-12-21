#include "Mesh.h"
#include "DepthMapReader.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

using namespace std;

Mesh buildMesh(const DepthMap& depthMap)
{
    Mesh mesh;

    const int height = depthMap.height;
    const int width = depthMap.width;

    if (height < 2 || width < 2)
        return mesh;

    double minDepth = numeric_limits<double>::max();
    double maxDepth = numeric_limits<double>::lowest();

    for (double value : depthMap.data)
    {
        if (value > 0.0)
        {
            minDepth = min(minDepth, value);
            maxDepth = max(maxDepth, value);
        }
    }

    if (minDepth == numeric_limits<double>::max())
        return mesh;

    // Создаём вершины
    vector<int> vertexIndices(height * width, -1);

    for (int row = 0; row < height; ++row)
    {
        for (int col = 0; col < width; ++col)
        {
            const double depth = depthMap.data[row * width + col];

            if (depth == 0.0)
                continue;

            float x = -1.0f + 2.0f * col / (width - 1);
            float y = 1.0f - 2.0f * row / (height - 1);

            float z = (maxDepth == minDepth)
                ? 0.0f
                : static_cast<float>(
                    1.2 * (depth - minDepth) / (maxDepth - minDepth) - 0.6
                    );

            vertexIndices[row * width + col] =
                static_cast<int>(mesh.vertices.size());

            mesh.vertices.push_back({
                glm::vec3(x, y, z),
                glm::vec3(0.0f)
                });
        }
    }

    // Формируем треугольники
    for (int row = 0; row < height - 1; ++row)
    {
        for (int col = 0; col < width - 1; ++col)
        {
            int a = vertexIndices[row * width + col];
            int b = vertexIndices[row * width + col + 1];
            int c = vertexIndices[(row + 1) * width + col];
            int d = vertexIndices[(row + 1) * width + col + 1];

            if (a >= 0 && b >= 0 && c >= 0)
                mesh.triangles.emplace_back(a, c, b);

            if (b >= 0 && c >= 0 && d >= 0)
                mesh.triangles.emplace_back(b, c, d);
        }
    }

    // Вычисляем нормали вершин
    for (const auto& triangle : mesh.triangles)
    {
        const glm::vec3& a = mesh.vertices[triangle.x].position;
        const glm::vec3& b = mesh.vertices[triangle.y].position;
        const glm::vec3& c = mesh.vertices[triangle.z].position;

        glm::vec3 normal = glm::cross(b - a, c - a);

        if (glm::length(normal) > 0.000001f)
        {
            mesh.vertices[triangle.x].normal += normal;
            mesh.vertices[triangle.y].normal += normal;
            mesh.vertices[triangle.z].normal += normal;
        }
    }

    for (auto& vertex : mesh.vertices)
    {
        if (glm::length(vertex.normal) > 0.000001f)
            vertex.normal = glm::normalize(vertex.normal);
        else
            vertex.normal = glm::vec3(0.0f, 0.0f, 1.0f);
    }

    cout << "\n3D mesh created!\n";
    cout << "Vertices: " << mesh.vertices.size() << '\n';
    cout << "Triangles: " << mesh.triangles.size() << '\n';

    return mesh;
}