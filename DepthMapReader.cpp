#include "DepthMapReader.h"

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdint>
#include <limits>

bool readDepthMap(const std::string& filename, DepthMap& map)
{
    // Открываем файл в бинарном режиме
    std::ifstream file(filename, std::ios::binary);

    if (!file.is_open())
    {
        std::cerr << "Error: cannot open file " << filename << '\n';
        return false;
    }

    double heightValue;
    double widthValue;

    // Считываем высоту и ширину
    file.read(reinterpret_cast<char*>(&heightValue), sizeof(double));
    file.read(reinterpret_cast<char*>(&widthValue), sizeof(double));

    if (!file)
    {
        std::cerr << "Error: cannot read image dimensions\n";
        return false;
    }

    // Проверяем корректность размеров
    if (!std::isfinite(heightValue) || !std::isfinite(widthValue) ||
        heightValue <= 0 || widthValue <= 0 ||
        std::floor(heightValue) != heightValue ||
        std::floor(widthValue) != widthValue ||
        heightValue > std::numeric_limits<int>::max() ||
        widthValue > std::numeric_limits<int>::max())
    {
        std::cerr << "Error: invalid image dimensions\n";
        return false;
    }

    int height = static_cast<int>(heightValue);
    int width = static_cast<int>(widthValue);

    // Проверяем, что количество элементов не переполнит размер массива
    const std::uint64_t elementCount =
        static_cast<std::uint64_t>(height) * width;

    if (elementCount > std::numeric_limits<std::size_t>::max() / sizeof(double))
    {
        std::cerr << "Error: image is too large\n";
        return false;
    }

    // Считываем значения глубины
    std::vector<double> data(static_cast<std::size_t>(elementCount));

    file.read(
        reinterpret_cast<char*>(data.data()),
        static_cast<std::streamsize>(elementCount * sizeof(double))
    );

    if (!file)
    {
        std::cerr << "Error: incomplete depth data\n";
        return false;
    }

    // Проверяем отсутствие лишних данных после карты
    char extraByte;

    if (file.read(&extraByte, 1))
    {
        std::cerr << "Error: unexpected extra data in file\n";
        return false;
    }

    // Проверяем значения глубины
    double minDepth = std::numeric_limits<double>::max();
    double maxDepth = 0.0;

    std::size_t zeroCount = 0;
    std::size_t validCount = 0;

    for (double value : data)
    {
        if (!std::isfinite(value) || value < 0)
        {
            std::cerr << "Error: invalid depth value\n";
            return false;
        }

        if (value == 0.0)
        {
            zeroCount++;
        }
        else
        {
            validCount++;

            if (value < minDepth)
                minDepth = value;

            if (value > maxDepth)
                maxDepth = value;
        }
    }

    // Сохраняем результат в структуру
    map.height = height;
    map.width = width;
    map.data = std::move(data);

    // Выводим информацию о карте
    std::cout << "Depth map loaded successfully!\n";
    std::cout << "Height: " << map.height << '\n';
    std::cout << "Width: " << map.width << '\n';
    std::cout << "Total elements: " << elementCount << '\n';
    std::cout << "Zero values: " << zeroCount << '\n';
    std::cout << "Valid values: " << validCount << '\n';

    if (validCount > 0)
    {
        std::cout << "Minimum depth: " << minDepth << '\n';
        std::cout << "Maximum depth: " << maxDepth << '\n';
    }
    else
    {
        std::cout << "Warning: depth map contains no valid points\n";
    }

    return true;
}