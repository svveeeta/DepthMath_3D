#include "Renderer.h"

#include <cmath>
#include <limits>
#include <algorithm>

Renderer::Renderer(int width, int height)
    : width(width), height(height)
{
}


Image Renderer::render(
    const Mesh& mesh,
    const LightingSettings& lighting
)
{
    Image image;

    image.width = width;
    image.height = height;

    // Создаём изображение с чёрным фоном
    image.pixels.resize(
        width * height,
        glm::vec3(0.0f)
    );

    // Инициализируем Z-buffer
    image.depthBuffer.resize(
        width * height,
        std::numeric_limits<float>::infinity()
    );

    // Перебираем все треугольники сетки
    for (const glm::uvec3& triangle : mesh.triangles)
    {
        // Получаем индексы вершин
        unsigned int i0 = triangle.x;
        unsigned int i1 = triangle.y;
        unsigned int i2 = triangle.z;

        // Проверяем корректность индексов
        if (i0 >= mesh.vertices.size() ||
            i1 >= mesh.vertices.size() ||
            i2 >= mesh.vertices.size())
        {
            continue;
        }

        // Получаем трёхмерные координаты вершин
        const glm::vec3& p0 = mesh.vertices[i0].position;
        const glm::vec3& p1 = mesh.vertices[i1].position;
        const glm::vec3& p2 = mesh.vertices[i2].position;

        // Проецируем вершины на экран
        glm::vec2 a = project(p0);
        glm::vec2 b = project(p1);
        glm::vec2 c = project(p2);

        // Находим ограничивающий прямоугольник треугольника
        int minX = std::max(0, static_cast<int>(
            std::floor(std::min({ a.x, b.x, c.x }))
            ));

        int maxX = std::min(width - 1, static_cast<int>(
            std::ceil(std::max({ a.x, b.x, c.x }))
            ));

        int minY = std::max(0, static_cast<int>(
            std::floor(std::min({ a.y, b.y, c.y }))
            ));

        int maxY = std::min(height - 1, static_cast<int>(
            std::ceil(std::max({ a.y, b.y, c.y }))
            ));

        // Перебираем пиксели внутри ограничивающего прямоугольника
        for (int y = minY; y <= maxY; ++y)
        {
            for (int x = minX; x <= maxX; ++x)
            {
                // Проверяем положение центра пикселя
                glm::vec2 pixel(
                    x + 0.5f,
                    y + 0.5f
                );

                glm::vec3 weights;

                if (!insideTriangle(pixel, a, b, c, weights))
                {
                    continue;
                }

                // Интерполируем координату Z
                float z =
                    weights.x * p0.z +
                    weights.y * p1.z +
                    weights.z * p2.z;

                // Интерполируем нормаль поверхности
                glm::vec3 n0 = mesh.vertices[i0].normal;
                glm::vec3 n1 = mesh.vertices[i1].normal;
                glm::vec3 n2 = mesh.vertices[i2].normal;

                glm::vec3 interpolatedNormal =
                    weights.x * n0 +
                    weights.y * n1 +
                    weights.z * n2;

                // Нормализуем полученную нормаль
                if (glm::length(interpolatedNormal) > 1e-8f)
                {
                    interpolatedNormal = glm::normalize(interpolatedNormal);
                }
                else
                {
                    continue;
                }

                // Интерполируем положение точки поверхности
                glm::vec3 interpolatedPosition =
                    weights.x * p0 +
                    weights.y * p1 +
                    weights.z * p2;

                // Камера находится со стороны положительной оси Z.
                // Поэтому преобразуем глубину так, чтобы меньшее значение
                // соответствовало более близкой точке.
                float depth = -z;

                int index = y * width + x;

                // Проверяем, находится ли фрагмент ближе предыдущего
                if (depth < image.depthBuffer[index])
                {
                    image.depthBuffer[index] = depth;

                    // Вычисляем интенсивность освещения
                    glm::vec3 lightingColor = calculateLighting(
                        interpolatedPosition,
                        interpolatedNormal,
                        lighting
                    );

                    // Ограничиваем значения цвета диапазоном [0; 1]
                    lightingColor = glm::clamp(
                        lightingColor,
                        glm::vec3(0.0f),
                        glm::vec3(1.0f)
                    );

                    // Применяем базовый цвет поверхности
                    glm::vec3 baseColor(0.65f, 0.65f, 0.65f);

                    image.pixels[index] = baseColor * lightingColor;
                }
            }
        }
    }

    return image;
}


glm::vec2 Renderer::project(const glm::vec3& position) const
{
    // Преобразуем координаты [-1; 1] в координаты экрана
    float screenX = (position.x + 1.0f) * 0.5f * width;

    float screenY = (1.0f - (position.y + 1.0f) * 0.5f) * height;

    return glm::vec2(screenX, screenY);
}

//glm::vec2 Renderer::project(const glm::vec3& position) const
//{
//    // Оставляем отступы по краям изображения
//    const float margin = 0.1f;
//
//    float scaleX = width * (1.0f - 2.0f * margin);
//    float scaleY = height * (1.0f - 2.0f * margin);
//
//    float screenX = width * margin +
//        (position.x + 1.0f) * 0.5f * scaleX;
//
//    float screenY = height * margin +
//        (1.0f - (position.y + 1.0f) * 0.5f) * scaleY;
//
//    return glm::vec2(screenX, screenY);
//}

bool Renderer::insideTriangle(
    const glm::vec2& p,
    const glm::vec2& a,
    const glm::vec2& b,
    const glm::vec2& c,
    glm::vec3& weights
) const
{
    glm::vec2 v0 = b - a;
    glm::vec2 v1 = c - a;
    glm::vec2 v2 = p - a;

    float d00 = glm::dot(v0, v0);
    float d01 = glm::dot(v0, v1);
    float d11 = glm::dot(v1, v1);
    float d20 = glm::dot(v2, v0);
    float d21 = glm::dot(v2, v1);

    float denominator = d00 * d11 - d01 * d01;

    if (std::abs(denominator) < 1e-8f)
        return false;

    float v = (d11 * d20 - d01 * d21) / denominator;
    float w = (d00 * d21 - d01 * d20) / denominator;
    float u = 1.0f - v - w;

    weights = glm::vec3(u, v, w);

    return u >= 0.0f && v >= 0.0f && w >= 0.0f;
}
