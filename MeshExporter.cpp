
#include "MeshExporter.h"

#include <fstream>
#include <iomanip>
#include <iostream>

bool exportOBJ(const Mesh& mesh, const std::string& filename)
{
    std::ofstream file(filename);

    if (!file.is_open())
    {
        std::cerr << "Failed to create OBJ file: "
            << filename << '\n';
        return false;
    }

    file << std::fixed << std::setprecision(6);

    file << "# 3D mesh exported from DepthMapLighting\n";
    file << "# Vertices: " << mesh.vertices.size() << '\n';
    file << "# Triangles: " << mesh.triangles.size() << "\n\n";

    // Запись координат вершин
    for (const Vertex& vertex : mesh.vertices)
    {
        file << "v "
            << vertex.position.x << ' '
            << vertex.position.y << ' '
            << vertex.position.z << '\n';
    }

    file << '\n';

    // Запись нормалей
    for (const Vertex& vertex : mesh.vertices)
    {
        file << "vn "
            << vertex.normal.x << ' '
            << vertex.normal.y << ' '
            << vertex.normal.z << '\n';
    }

    file << '\n';

    // Запись треугольных граней
    for (const glm::uvec3& triangle : mesh.triangles)
    {
        unsigned int i0 = triangle.x;
        unsigned int i1 = triangle.y;
        unsigned int i2 = triangle.z;

        if (i0 >= mesh.vertices.size() ||
            i1 >= mesh.vertices.size() ||
            i2 >= mesh.vertices.size())
        {
            continue;
        }

        // В OBJ индексация начинается с 1
        file << "f "
            << i0 + 1 << "//" << i0 + 1 << ' '
            << i1 + 1 << "//" << i1 + 1 << ' '
            << i2 + 1 << "//" << i2 + 1 << '\n';
    }

    file.close();

    if (!file)
    {
        std::cerr << "Error while writing OBJ file!\n";
        return false;
    }

    std::cout << "OBJ file exported successfully!\n";
    std::cout << "File: " << filename << '\n';

    return true;
}


bool exportPLY(const Mesh& mesh, const std::string& filename)
{
    std::ofstream file(filename);

    if (!file.is_open())
    {
        std::cerr << "Failed to create PLY file: "
            << filename << '\n';
        return false;
    }

    file << std::fixed << std::setprecision(6);

    // Заголовок PLY
    file << "ply\n";
    file << "format ascii 1.0\n";
    file << "comment 3D mesh exported from DepthMapLighting\n";

    file << "element vertex " << mesh.vertices.size() << '\n';
    file << "property float x\n";
    file << "property float y\n";
    file << "property float z\n";
    file << "property float nx\n";
    file << "property float ny\n";
    file << "property float nz\n";

    file << "element face " << mesh.triangles.size() << '\n';
    file << "property list uchar int vertex_indices\n";
    file << "end_header\n";

    // Запись вершин и нормалей
    for (const Vertex& vertex : mesh.vertices)
    {
        file << vertex.position.x << ' '
            << vertex.position.y << ' '
            << vertex.position.z << ' '
            << vertex.normal.x << ' '
            << vertex.normal.y << ' '
            << vertex.normal.z << '\n';
    }

    // Запись треугольных граней
    for (const glm::uvec3& triangle : mesh.triangles)
    {
        unsigned int i0 = triangle.x;
        unsigned int i1 = triangle.y;
        unsigned int i2 = triangle.z;

        if (i0 >= mesh.vertices.size() ||
            i1 >= mesh.vertices.size() ||
            i2 >= mesh.vertices.size())
        {
            continue;
        }

        file << "3 "
            << i0 << ' '
            << i1 << ' '
            << i2 << '\n';
    }

    file.close();

    if (!file)
    {
        std::cerr << "Error while writing PLY file!\n";
        return false;
    }

    std::cout << "PLY file exported successfully!\n";
    std::cout << "File: " << filename << '\n';

    return true;
}


bool exportSTL(const Mesh& mesh, const std::string& filename)
{
    std::ofstream file(filename);

    if (!file.is_open())
    {
        std::cerr << "Failed to create STL file: "
            << filename << '\n';
        return false;
    }

    file << std::fixed << std::setprecision(6);

    file << "solid DepthMapLighting\n";

    for (const glm::uvec3& triangle : mesh.triangles)
    {
        unsigned int i0 = triangle.x;
        unsigned int i1 = triangle.y;
        unsigned int i2 = triangle.z;

        if (i0 >= mesh.vertices.size() ||
            i1 >= mesh.vertices.size() ||
            i2 >= mesh.vertices.size())
        {
            continue;
        }

        const glm::vec3& p0 = mesh.vertices[i0].position;
        const glm::vec3& p1 = mesh.vertices[i1].position;
        const glm::vec3& p2 = mesh.vertices[i2].position;

        // Вычисление нормали треугольника
        glm::vec3 normal = glm::cross(p1 - p0, p2 - p0);

        if (glm::length(normal) > 1e-8f)
            normal = glm::normalize(normal);
        else
            normal = glm::vec3(0.0f);

        file << "  facet normal "
            << normal.x << ' '
            << normal.y << ' '
            << normal.z << '\n';

        file << "    outer loop\n";

        file << "      vertex "
            << p0.x << ' ' << p0.y << ' ' << p0.z << '\n';

        file << "      vertex "
            << p1.x << ' ' << p1.y << ' ' << p1.z << '\n';

        file << "      vertex "
            << p2.x << ' ' << p2.y << ' ' << p2.z << '\n';

        file << "    endloop\n";
        file << "  endfacet\n";
    }

    file << "endsolid DepthMapLighting\n";

    file.close();

    if (!file)
    {
        std::cerr << "Error while writing STL file!\n";
        return false;
    }

    std::cout << "STL file exported successfully!\n";
    std::cout << "File: " << filename << '\n';

    return true;
}
