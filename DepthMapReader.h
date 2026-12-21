#pragma once

#include <vector>
#include <string>

struct DepthMap
{
    int height;
    int width;
    std::vector<double> data;
};

// Функция чтения DAT-файла, возвращает результат проверки
bool readDepthMap(const std::string & filename, DepthMap & map);
