//#include <GL/glew.h>
//#include <GLFW/glfw3.h>
//#include <glm.hpp>
//#include <gtc/matrix_transform.hpp>
//#include <gtc/type_ptr.hpp>
//#include <iostream>
//#include <fstream>
//#include <vector>
//#include <string>
//#include <sstream>
//
//
//using namespace std;
//using namespace glm;
//
//struct Vertex {
//    vec3 position;
//    vec3 normal;
//    vec3 color;
//};
//
//// --- Загрузка SMF модели ---
//bool loadSMF(const string& filename, vector<Vertex>& vertices, vec3& centroid) {
//    ifstream file(filename);
//    if (!file.is_open()) {
//        cerr << "Не удалось открыть файл модели: " << filename << endl;
//        return false;
//    }
//
//    vector<vec3> positions;
//    string line;
//    while (getline(file, line)) {
//        if (line.empty()) continue;
//        stringstream ss(line);
//        char type;
//        ss >> type;
//
//        if (type == 'v') {
//            float x, y, z;
//            ss >> x >> y >> z;
//            positions.push_back(vec3(x, y, z));
//        }
//        else if (type == 'f') {
//            int a, b, c;
//            ss >> a >> b >> c;
//            vertices.push_back({ positions[a - 1], vec3(0), vec3(0) });
//            vertices.push_back({ positions[b - 1], vec3(0), vec3(0) });
//            vertices.push_back({ positions[c - 1], vec3(0), vec3(0) });
//        }
//    }
//    file.close();
//
//    // --- Центрирование модели ---
//    centroid = vec3(0.0f);
//    for (auto& p : positions) centroid += p;
//    centroid /= (float)positions.size();
//
//    for (auto& v : vertices)
//        v.position -= centroid;
//
//    // --- Вычисление нормалей и цветов ---
//    for (size_t i = 0; i < vertices.size(); i += 3) {
//        vec3 v0 = vertices[i].position;
//        vec3 v1 = vertices[i + 1].position;
//        vec3 v2 = vertices[i + 2].position;
//
//        vec3 edge1 = v1 - v0;
//        vec3 edge2 = v2 - v0;
//        vec3 normal = normalize(cross(edge1, edge2));
//
//        vec3 color = abs(normal);
//        vertices[i].normal = normal;   vertices[i].color = color;
//        vertices[i + 1].normal = normal; vertices[i + 1].color = color;
//        vertices[i + 2].normal = normal; vertices[i + 2].color = color;
//    }
//
//    // --- Проверка ---
//    cout << "Loaded " << positions.size() << " vertices and " << vertices.size() / 3 << " triangles\n";
//    cout << "Centroid: " << centroid.x << ", " << centroid.y << ", " << centroid.z << endl;
//
//    if (vertices.size() / 3 < 100)
//        cerr << "⚠️ Внимание: модель содержит меньше 100 треугольников!" << endl;
//
//    return true;
//}
//
//// --- Шейдеры ---
//const char* vertexShaderSource = R"(
//#version 330 core
//layout(location = 0) in vec3 aPos;
//layout(location = 1) in vec3 aColor;
//out vec3 ourColor;
//uniform mat4 model;
//uniform mat4 view;
//uniform mat4 projection;
//void main() {
//    gl_Position = projection * view * model * vec4(aPos, 1.0);
//    ourColor = aColor;
//}
//)";
//
//const char* fragmentShaderSource = R"(
//#version 330 core
//in vec3 ourColor;
//out vec4 FragColor;
//void main() {
//    FragColor = vec4(ourColor, 1.0);
//}
//)";
//
//// --- Создание шейдерной программы ---
//GLuint createShaderProgram() {
//    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
//    glShaderSource(vertexShader, 1, &vertexShaderSource, nullptr);
//    glCompileShader(vertexShader);
//
//    GLint success;
//    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
//    if (!success) {
//        cerr << "Ошибка компиляции вершинного шейдера!" << endl;
//        exit(-1);
//    }
//
//    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
//    glShaderSource(fragmentShader, 1, &fragmentShaderSource, nullptr);
//    glCompileShader(fragmentShader);
//
//    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
//    if (!success) {
//        cerr << "Ошибка компиляции фрагментного шейдера!" << endl;
//        exit(-1);
//    }
//
//    GLuint shaderProgram = glCreateProgram();
//    glAttachShader(shaderProgram, vertexShader);
//    glAttachShader(shaderProgram, fragmentShader);
//    glLinkProgram(shaderProgram);
//
//    glDeleteShader(vertexShader);
//    glDeleteShader(fragmentShader);
//
//    return shaderProgram;
//}
//
//
//int main(int argc, char** argv) {
//    if (argc < 2) {
//        cerr << "Usage: " << argv[0] << " <model.smf>" << endl;
//        return 1;
//    }
//
//    string modelPath = argv[1];
//    vector<Vertex> vertices;
//    vec3 centroid;
//
//    if (!loadSMF(modelPath, vertices, centroid)) {
//        return 1;
//    }
//
//    // --- Инициализация OpenGL ---
//    if (!glfwInit()) {
//        cerr << "Ошибка инициализации GLFW" << endl;
//        return -1;
//    }
//
//    GLFWwindow* window = glfwCreateWindow(1280, 720, "SMF Viewer", nullptr, nullptr);
//    if (!window) {
//        cerr << "Ошибка создания окна GLFW" << endl;
//        glfwTerminate();
//        return -1;
//    }
//
//    glfwMakeContextCurrent(window);
//    glewExperimental = GL_TRUE;
//    if (glewInit() != GLEW_OK) {
//        cerr << "Ошибка инициализации GLEW" << endl;
//        return -1;
//    }
//
//    glEnable(GL_DEPTH_TEST);
//
//    GLuint shaderProgram = createShaderProgram();
//
//    GLuint VAO, VBO;
//    glGenVertexArrays(1, &VAO);
//    glGenBuffers(1, &VBO);
//
//    glBindVertexArray(VAO);
//    glBindBuffer(GL_ARRAY_BUFFER, VBO);
//    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
//
//    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
//    glEnableVertexAttribArray(0);
//    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));
//    glEnableVertexAttribArray(1);
//
//    glBindVertexArray(0);
//
//    // --- Камера ---
//    float radius = 5.0f;
//    float theta = 0.0f;
//    float height = 1.0f;
//    bool usePerspective = true;
//
//    double lastTime = glfwGetTime();
//    const float speed = 1.5f;
//
//    while (!glfwWindowShouldClose(window)) {
//        double currentTime = glfwGetTime();
//        float dt = (float)(currentTime - lastTime);
//        lastTime = currentTime;
//
//        // Управление
//        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) theta += speed * dt;
//        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) theta -= speed * dt;
//        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) radius -= speed * dt;
//        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) radius += speed * dt;
//        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) height += speed * dt;
//        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) height -= speed * dt;
//
//        if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) usePerspective = true;
//        if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) usePerspective = false;
//
//        // --- Матрицы ---
//        vec3 cameraPos = vec3(radius * sin(theta), height, radius * cos(theta));
//        mat4 view = lookAt(cameraPos, vec3(0.0f), vec3(0.0f, 1.0f, 0.0f));
//
//        mat4 projection = usePerspective ?
//            perspective(radians(45.0f), 1280.0f / 720.0f, 0.1f, 100.0f) :
//            ortho(-5.0f, 5.0f, -5.0f, 5.0f, 0.1f, 100.0f);
//
//        mat4 model = scale(mat4(1.0f), vec3(0.5f));
//
//        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
//        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
//
//        glUseProgram(shaderProgram);
//        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, value_ptr(model));
//        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, value_ptr(view));
//        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, value_ptr(projection));
//
//        glBindVertexArray(VAO);
//        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertices.size());
//        glBindVertexArray(0);
//
//        glfwSwapBuffers(window);
//        glfwPollEvents();
//    }
//
//    glfwTerminate();
//    return 0;
//}
