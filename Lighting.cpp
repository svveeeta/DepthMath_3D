#include "Lighting.h"

#include <algorithm>
#include <cmath>

using namespace std;

namespace
{
    const float PI = 3.14159265359f;
    const float EPSILON = 0.000001f;

    // Ограничение значений диапазоном [0, 1]
    float clamp01(float value)
    {
        return clamp(value, 0.0f, 1.0f);
    }

    // Диффузная модель Ламберта
    glm::vec3 calculateLambert(
        const glm::vec3& N,
        const glm::vec3& L,
        float intensity)
    {
        float diffuse = max(glm::dot(N, L), 0.0f);

        return glm::vec3(diffuse * intensity);
    }

    // Модель Фонга
    glm::vec3 calculatePhong(
        const glm::vec3& N,
        const glm::vec3& L,
        const glm::vec3& V,
        float intensity,
        const LightingSettings& settings)
    {
        // Фоновая составляющая
        glm::vec3 ambient(
            settings.ambientStrength
        );

        // Диффузная составляющая
        float diffuseFactor = max(glm::dot(N, L), 0.0f);

        glm::vec3 diffuse(
            settings.diffuseStrength *
            diffuseFactor *
            intensity
        );

        // Зеркальная составляющая
        glm::vec3 R = glm::reflect(-L, N);

        float specularFactor = pow(
            max(glm::dot(R, V), 0.0f),
            settings.shininess
        );

        glm::vec3 specular(
            settings.specularStrength *
            specularFactor *
            intensity
        );

        // Если источник света находится за поверхностью,
        // зеркальная составляющая не учитывается
        if (diffuseFactor <= 0.0f)
            specular = glm::vec3(0.0f);

        return ambient + diffuse + specular;
    }

    // Распределение микрограней GGX
    float distributionGGX(
        const glm::vec3& N,
        const glm::vec3& H,
        float roughness)
    {
        float a = roughness * roughness;
        float a2 = a * a;

        float NdotH = max(glm::dot(N, H), 0.0f);
        float NdotH2 = NdotH * NdotH;

        float denominator =
            NdotH2 * (a2 - 1.0f) + 1.0f;

        denominator = PI * denominator * denominator;

        return a2 / max(denominator, EPSILON);
    }

    // Геометрическая функция Шлика — GGX
    float geometrySchlickGGX(float NdotX, float roughness)
    {
        float r = roughness + 1.0f;
        float k = (r * r) / 8.0f;

        return NdotX / (NdotX * (1.0f - k) + k);
    }

    // Геометрическое затенение
    float geometrySmith(
        const glm::vec3& N,
        const glm::vec3& V,
        const glm::vec3& L,
        float roughness)
    {
        float NdotV = max(glm::dot(N, V), 0.0f);
        float NdotL = max(glm::dot(N, L), 0.0f);

        float ggxV = geometrySchlickGGX(NdotV, roughness);
        float ggxL = geometrySchlickGGX(NdotL, roughness);

        return ggxV * ggxL;
    }

    // Приближение Френеля Шлика
    glm::vec3 fresnelSchlick(
        float cosTheta,
        const glm::vec3& F0)
    {
        return F0 + (glm::vec3(1.0f) - F0) *
            pow(1.0f - clamp01(cosTheta), 5.0f);
    }

    // Модель Торренса — Спэрроу (Cook–Torrance)
    glm::vec3 calculateTorranceSparrow(
        const glm::vec3& N,
        const glm::vec3& L,
        const glm::vec3& V,
        float intensity,
        const LightingSettings& settings)
    {
        float NdotL = max(glm::dot(N, L), 0.0f);
        float NdotV = max(glm::dot(N, V), 0.0f);

        if (NdotL <= 0.0f || NdotV <= 0.0f)
            return glm::vec3(0.0f);

        // Полувектор между светом и наблюдателем
        glm::vec3 H = glm::normalize(L + V);

        float roughness = std::clamp(
            settings.roughness, 0.05f, 1.0f
        );

        float metallic = clamp01(settings.metallic);

        // Базовая отражательная способность
        glm::vec3 F0 = glm::mix(
            glm::vec3(0.04f),
            glm::vec3(0.8f),
            metallic
        );

        // Распределение микрограней
        float D = distributionGGX(N, H, roughness);

        // Геометрическое затенение
        float G = geometrySmith(N, V, L, roughness);

        // Эффект Френеля
        glm::vec3 F = fresnelSchlick(
            max(glm::dot(H, V), 0.0f),
            F0
        );

        // Зеркальная составляющая BRDF
        glm::vec3 specular =
            (D * G * F) /
            max(4.0f * NdotV * NdotL, EPSILON);

        // Диффузная составляющая
        glm::vec3 kD =
            (glm::vec3(1.0f) - F) * (1.0f - metallic);

        glm::vec3 diffuse = kD / PI;

        return (diffuse + specular) *
            intensity * NdotL;
    }
}

// Основная функция расчёта освещения
glm::vec3 calculateLighting(
    const glm::vec3& position,
    const glm::vec3& normal,
    const LightingSettings& settings)
{
    // Нормализуем нормаль
    if (glm::length(normal) < EPSILON)
        return glm::vec3(0.0f);

    glm::vec3 N = glm::normalize(normal);

    // Направление на источник света
    glm::vec3 lightDirection =
        settings.lightPosition - position;

    if (glm::length(lightDirection) < EPSILON)
        return glm::vec3(0.0f);

    glm::vec3 L = glm::normalize(lightDirection);

    // Направление на наблюдателя
    glm::vec3 viewDirection =
        settings.cameraPosition - position;

    if (glm::length(viewDirection) < EPSILON)
        return glm::vec3(0.0f);

    glm::vec3 V = glm::normalize(viewDirection);

    float intensity = max(settings.lightIntensity, 0.0f);

    // Выбор модели отражения
    switch (settings.model)
    {
    case ReflectionModel::Lambert:
        return calculateLambert(N, L, intensity);

    case ReflectionModel::Phong:
        return calculatePhong(N, L, V, intensity, settings);

    case ReflectionModel::TorranceSparrow:
        return calculateTorranceSparrow(
            N, L, V, intensity, settings
        );

    default:
        return glm::vec3(0.0f);
    }
}