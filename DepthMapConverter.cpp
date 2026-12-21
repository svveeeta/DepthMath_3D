#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <limits>

#define GLFW_INCLUDE_NONE
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>


using namespace std;

// Функция чтения карты глубины
bool readDepthMap(
    const string& filename,
    int& height,
    int& width,
    vector<double>& depth)
{
    // Открываем бинарный файл
    ifstream file(filename, ios::binary);

    if (!file.is_open())
    {
        cerr << "Cannot open file: " << filename << endl;
        return false;
    }

    // Считываем высоту и ширину
    double h, w;

    file.read(reinterpret_cast<char*>(&h), sizeof(double));
    file.read(reinterpret_cast<char*>(&w), sizeof(double));

    if (!file || !isfinite(h) || !isfinite(w) ||
        h <= 0 || w <= 0 ||
        floor(h) != h || floor(w) != w ||
        h > 100000 || w > 100000)
    {
        cerr << "Invalid file header!" << endl;
        return false;
    }

    height = static_cast<int>(h);
    width = static_cast<int>(w);

    // Выделяем память под карту глубины
    depth.resize(static_cast<size_t>(height) * width);

    // Считываем значения глубины
    file.read(
        reinterpret_cast<char*>(depth.data()),
        depth.size() * sizeof(double)
    );

    if (!file)
    {
        cerr << "Error reading depth data!" << endl;
        return false;
    }

    // Проверяем отсутствие дополнительных данных
    if (file.peek() != EOF)
    {
        cerr << "Unexpected extra data in file!" << endl;
        return false;
    }

    // Проверяем корректность значений
    for (double value : depth)
    {
        if (!isfinite(value) || value < 0)
        {
            cerr << "Invalid depth value!" << endl;
            return false;
        }
    }

    file.close();

    return true;
}

// Структура трехмерной вершины
struct Vertex {
    float x;
    float y;
    float z;
};


//построение трехмерной поверхности
vector<Vertex> buildMesh(
    const vector<double>& depth,
    int height,
    int width)
{
    vector<Vertex> mesh;

    double minDepth = numeric_limits<double>::max();
    double maxDepth = numeric_limits<double>::lowest();

    // Определяем диапазон глубины
    for (double value : depth)
    {
        if (value > 0)
        {
            minDepth = min(minDepth, value);
            maxDepth = max(maxDepth, value);
        }
    }

    if (minDepth == maxDepth)
        return mesh;

    // Преобразование координат
    auto getVertex = [&](int row, int col)
        {
            double d = depth[row * width + col];

            Vertex v;

            v.x = static_cast<float>(
                (double(col) / (width - 1) - 0.5) * 2.0
                );

            v.y = static_cast<float>(
                (0.5 - double(row) / (height - 1)) * 2.0
                );

            v.z = static_cast<float>(
                ((d - minDepth) / (maxDepth - minDepth) - 0.5) * 1.2
                );

            return v;
        };

    // Проходим по всем соседним ячейкам карты
    for (int row = 0; row < height - 1; row++)
    {
        for (int col = 0; col < width - 1; col++)
        {
            int i00 = row * width + col;
            int i01 = i00 + 1;
            int i10 = (row + 1) * width + col;
            int i11 = i10 + 1;

            // Первый треугольник
            if (depth[i00] > 0 &&
                depth[i01] > 0 &&
                depth[i10] > 0)
            {
                mesh.push_back(getVertex(row, col));
                mesh.push_back(getVertex(row, col + 1));
                mesh.push_back(getVertex(row + 1, col));
            }

            // Второй треугольник
            if (depth[i01] > 0 &&
                depth[i11] > 0 &&
                depth[i10] > 0)
            {
                mesh.push_back(getVertex(row, col + 1));
                mesh.push_back(getVertex(row + 1, col + 1));
                mesh.push_back(getVertex(row + 1, col));
            }
        }
    }

    return mesh;
}

// Сохранение модели
bool saveToPLY(const string& filename, const vector<Vertex>& mesh)
{
    if (mesh.empty() || mesh.size() % 3 != 0)
    {
        cerr << "Error: invalid mesh!" << endl;
        return false;
    }

    ofstream file(filename);

    if (!file.is_open())
    {
        cerr << "Error: cannot create PLY file!" << endl;
        return false;
    }

    size_t vertexCount = mesh.size();
    size_t faceCount = vertexCount / 3;

    // Заголовок PLY
    file << "ply\n";
    file << "format ascii 1.0\n";
    file << "element vertex " << vertexCount << "\n";
    file << "property float x\n";
    file << "property float y\n";
    file << "property float z\n";
    file << "element face " << faceCount << "\n";
    file << "property list uchar int vertex_indices\n";
    file << "end_header\n";

    // Запись координат вершин
    for (const Vertex& v : mesh)
    {
        file << v.x << " " << v.y << " " << v.z << "\n";
    }

    // Запись треугольных граней
    for (size_t i = 0; i < vertexCount; i += 3)
    {
        file << "3 " << i << " " << i + 1 << " " << i + 2 << "\n";
    }

    file.close();

    cout << "PLY file saved successfully!" << endl;
    cout << "Vertices: " << vertexCount << endl;
    cout << "Faces: " << faceCount << endl;

    return true;
}



int main()
{
    cout << "DepthMapConverter" << endl;
    cout << "========================" << endl;

    int height = 0;
    int width = 0;

    vector<double> depth;

    // Читаем карту глубины
    if (!readDepthMap(
        "DepthMap_13.dat",
        height,
        width,
        depth))
    {
        return -1;
    }

    cout << "Depth map loaded successfully!" << endl;
    cout << "Height: " << height << endl;
    cout << "Width: " << width << endl;
    cout << "Total elements: " << depth.size() << endl;

    // Анализируем значения глубины
    size_t zeroCount = 0;
    size_t validCount = 0;

    double minDepth = numeric_limits<double>::max();
    double maxDepth = numeric_limits<double>::lowest();

    for (double value : depth)
    {
        if (value == 0)
        {
            zeroCount++;
        }
        else
        {
            validCount++;
            minDepth = min(minDepth, value);
            maxDepth = max(maxDepth, value);
        }
    }

    cout << "Zero values: " << zeroCount << endl;
    cout << "Valid values: " << validCount << endl;
    cout << "Minimum depth: " << minDepth << endl;
    cout << "Maximum depth: " << maxDepth << endl;

    // Построение трехмерной модели
    vector<Vertex> mesh = buildMesh(depth, height, width);

    cout << "3D model created!" << endl;
    cout << "Number of triagle vertices: " << mesh.size() / 3 << endl;
    cout << "Number of triangles: " << mesh.size() / 3 << endl;
    cout << "Remainder: " << mesh.size() % 3 << endl;

    if (!saveToPLY("DepthMap_13.ply", mesh))
    {
        return -1;
    }

    // Инициализация GLFW
    if (!glfwInit())
    {
        cerr << "GLFW initialization failed!" << endl;
        return -1;
    }

    GLFWwindow* window = glfwCreateWindow(
        800, 600,
        "Depth Map Converter",
        nullptr,
        nullptr
    );

    if (!window)
    {
        cerr << "Window creation failed!" << endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Инициализация GLAD
    if (!gladLoadGL())
    {
        cerr << "GLAD initialization failed!" << endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    cout << "OpenGL version: "
        << glGetString(GL_VERSION) << endl;

    // Включаем проверку глубины
    glEnable(GL_DEPTH_TEST);

    // Главный цикл приложения
    while (!glfwWindowShouldClose(window))
    {
        int displayWidth, displayHeight;

        glfwGetFramebufferSize(
            window,
            &displayWidth,
            &displayHeight
        );

        glViewport(0, 0, displayWidth, displayHeight);

        // Очистка экрана
        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        // Настройка проекции
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        glOrtho(
            -1.5, 1.5,
            -1.5, 1.5,
            -5.0, 5.0
        );

        // Настройка положения модели
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glRotatef(55.0f, 1.0f, 0.0f, 0.0f);
        glRotatef(-25.0f, 0.0f, 0.0f, 1.0f);

        // Отрисовка треугольной поверхности
        glBegin(GL_TRIANGLES);

        for (const Vertex& v : mesh)
        {
            float t = (v.z + 0.6f) / 1.2f;

            glColor3f(
                t,
                0.3f,
                1.0f - t
            );

            glVertex3f(v.x, v.y, v.z);
        }

        glEnd();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}