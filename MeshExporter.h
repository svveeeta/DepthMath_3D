#pragma once

#include "Mesh.h"
#include <string>

bool exportOBJ(const Mesh& mesh, const std::string& filename);

bool exportPLY(const Mesh& mesh, const std::string& filename);

bool exportSTL(const Mesh& mesh, const std::string& filename);