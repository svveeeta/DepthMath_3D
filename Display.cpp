
#include "Display.h"

#include <iostream>
#include <vector>

#include <glad/glad.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

using namespace std;

void displayImage(const Image& image, const string& title)
{
    if (image.width <= 0 || image.height <= 0 ||
        image.pixels.size() !=
        static_cast<size_t>(image.width) * image.height)
    {
        cerr << "Invalid image data!\n";
        return;
    }

    // Инициализация GLFW
    if (!glfwInit())
    {
        cerr << "Failed to initialize GLFW!\n";
        return;
    }

    // Создаём контекст OpenGL с поддержкой старых функций вывода
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    GLFWwindow* window = glfwCreateWindow(
        image.width,
        image.height,
        title.c_str(),
        nullptr,
        nullptr
    );

    if (!window)
    {
        cerr << "Failed to create GLFW window!\n";
        glfwTerminate();
        return;
    }

    glfwMakeContextCurrent(window);

    // Инициализация GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cerr << "Failed to initialize GLAD!\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return;
    }

    // Подготавливаем данные изображения для OpenGL
    vector<float> pixelData;
    pixelData.reserve(image.pixels.size() * 3);

    for (const glm::vec3& color : image.pixels)
    {
        pixelData.push_back(color.r);
        pixelData.push_back(color.g);
        pixelData.push_back(color.b);
    }

    // Настраиваем область отображения
    glViewport(0, 0, image.width, image.height);

    // Отключаем проверку глубины:
    // глубина уже рассчитана нашим CPU-рендерером
    glDisable(GL_DEPTH_TEST);

    // Очищаем окно
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Настраиваем вывод пикселей
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glWindowPos2i(0, image.height - 1);

    // Переворачиваем изображение по вертикали
    glPixelZoom(1.0f, -1.0f);

    // Выводим RGB-изображение
    glDrawPixels(
        image.width,
        image.height,
        GL_RGB,
        GL_FLOAT,
        pixelData.data()
    );

    glPixelZoom(1.0f, 1.0f);

    glfwSwapBuffers(window);

    // Цикл обработки событий окна
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
    }

    // Освобождаем ресурсы
    glfwDestroyWindow(window);
    glfwTerminate();
}
