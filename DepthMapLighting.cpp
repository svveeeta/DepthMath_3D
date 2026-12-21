
#include <iostream>
#include <fstream>
#include <string>
#include <stdexcept>

#include <glad/glad.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>

#include "DepthMapReader.h"
#include "Mesh.h"
#include "Lighting.h"
#include "Renderer.h"
#include "Display.h"
#include "MeshExporter.h"

using namespace std;
using json = nlohmann::json;

int main()
{
    try
    {
        // Открываем файл конфигурации
        ifstream configFile("config.json");

        if (!configFile.is_open())
        {
            throw runtime_error("Cannot open config.json");
        }

        // Считываем настройки
        json config;
        configFile >> config;

        // Получаем имя входного файла
        string inputFile = config["input"]["file_name"];

        // Получаем имя выходного файла и формат
        string outputFile = config["output"]["file_name"];
        string outputFormat = config["output"]["format"];

        // Получаем выбранную модель отражения
        string reflectionModel = config["reflection_model"]["type"];

        ReflectionModel selectedModel;

        if (reflectionModel == "lambert")
        {
            selectedModel = ReflectionModel::Lambert;
        }
        else if (reflectionModel == "phong")
        {
            selectedModel = ReflectionModel::Phong;
        }
        else if (reflectionModel == "torrance_sparrow")
        {
            selectedModel = ReflectionModel::TorranceSparrow;
        }
        else
        {
            throw runtime_error("Unknown reflection model: " + reflectionModel);
        }

        // Получаем положение источника света
        glm::vec3 lightPosition(
            config["light"]["position"][0],
            config["light"]["position"][1],
            config["light"]["position"][2]
        );

        // Получаем интенсивность света
        float lightIntensity = config["light"]["intensity"];

        // Получаем положение камеры
        glm::vec3 cameraPosition(
            config["camera"]["position"][0],
            config["camera"]["position"][1],
            config["camera"]["position"][2]
        );

        // Выводим считанные настройки
        cout << "Configuration loaded successfully!\n\n";

        cout << "Input file: " << inputFile << '\n';
        cout << "Output file: " << outputFile << '\n';
        cout << "Output format: " << outputFormat << '\n';
        cout << "Reflection model: " << reflectionModel << '\n';

        cout << "Light position: "
            << lightPosition.x << ", "
            << lightPosition.y << ", "
            << lightPosition.z << '\n';

        cout << "Light intensity: " << lightIntensity << '\n';

        cout << "Camera position: "
            << cameraPosition.x << ", "
            << cameraPosition.y << ", "
            << cameraPosition.z << '\n';

        // Читаем карту глубины
        DepthMap depthMap;

        if (!readDepthMap(inputFile, depthMap))
        {
            return -1;
        }

        // Строим 3D-сетку
        Mesh mesh = buildMesh(depthMap);

        // Создаём настройки освещения
        LightingSettings lighting;

        lighting.model = selectedModel;

        lighting.lightPosition = lightPosition;
        lighting.cameraPosition = cameraPosition;
        lighting.lightIntensity = lightIntensity;

        lighting.ambientStrength = config["reflection_model"]["ambient"];
        lighting.diffuseStrength = config["reflection_model"]["diffuse"];
        lighting.specularStrength = config["reflection_model"]["specular"];
        lighting.shininess = config["reflection_model"]["shininess"];

        lighting.roughness = config["reflection_model"]["roughness"];
        lighting.metallic = config["reflection_model"]["metallic"];

        Renderer renderer(800, 600);

        Image image = renderer.render(mesh, lighting);

        cout << "\nRenderer test:\n";
        cout << "Image size: "
            << image.width << " x " << image.height << '\n';

        cout << "Number of pixels: "
            << image.pixels.size() << '\n';

        // Выводим изображение в окно
        displayImage(image, "Depth Map Lighting");

        // Экспорт изображения в трех форматах
        if (!exportOBJ(mesh, config["output"]["file_name"]))
        {
            std::cerr << "Failed to export 3D model!\n";
            return 1;
        }

        if (!exportPLY(mesh, "result.ply"))
        {
            std::cerr << "Failed to export PLY model!\n";
            return 1;
        }

        if (!exportSTL(mesh, "result.stl"))
        {
            std::cerr << "Failed to export STL model!\n";
            return 1;
        }

        // Проверяем выбранную модель освещения
        if (!mesh.vertices.empty())
        {
            glm::vec3 position = mesh.vertices[0].position;
            glm::vec3 normal = mesh.vertices[0].normal;

            lighting.model = selectedModel;

            glm::vec3 result = calculateLighting(
                position,
                normal,
                lighting
            );

            cout << "\nLighting test:\n";
            cout << "Selected model: " << reflectionModel << '\n';

            cout << "Result: "
                << result.r << ", "
                << result.g << ", "
                << result.b << '\n';
        }

        return 0;
    }
    catch (const exception& e)
    {
        cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
