#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "DepthMapReader.h"


struct Vertex
{
	glm::vec3 position;
	glm::vec3 normal;
};

struct Mesh
{
	std::vector<Vertex> vertices;
	std::vector<glm::uvec3> triangles;
};

Mesh buildMesh(const DepthMap& depthMap);
