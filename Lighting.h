#pragma once

#include <string>
#include <glm/glm.hpp>

// Выбранная модель отражения
enum class ReflectionModel
{
    Lambert,
    Phong,
    TorranceSparrow
};

// Параметры освещения
struct LightingSettings
{
    ReflectionModel model;

    glm::vec3 lightPosition;
    glm::vec3 cameraPosition;

    float lightIntensity;

    // Параметры модели Фонга
    float ambientStrength;
    float diffuseStrength;
    float specularStrength;
    float shininess;

    // Параметры модели Торренса — Спэрроу
    float roughness;
    float metallic;
};

// Вычисление освещения в отдельной точке поверхности
glm::vec3 calculateLighting(
    const glm::vec3& position,
    const glm::vec3& normal,
    const LightingSettings& settings
);