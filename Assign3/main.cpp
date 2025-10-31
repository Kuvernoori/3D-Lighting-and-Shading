#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <gtc/type_ptr.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
using namespace std;
using namespace glm;

// --- Vertex Structure ---
struct Vertex {
    vec3 position;
    vec3 normal;
    vec3 color;
};

// --- Material Structure ---
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

// --- Point Light Structure ---
struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool enabled = true;
};

// --- Global Variables ---
vector<Vertex> vertices;
vector<vec3> positions;
vector<vector<int>> faces;
vec3 centroid = vec3(0.0f);

bool usePhongShading = true;
int currentMaterial = 0;

// --- Materials (3 significantly different) ---
Material materials[3] = {
    // 0: EXACT MATERIAL FROM ASSIGNMENT (Bright white specular highlight)
    { vec3(0.6f, 0.2f, 0.2f), vec3(0.9f, 0.1f, 0.1f), vec3(0.8f, 0.8f, 0.8f), 80.0f },
    // 1: Metal (high shininess, low ambient)
    { vec3(0.05f, 0.05f, 0.05f), vec3(0.4f, 0.4f, 0.4f), vec3(0.9f, 0.9f, 0.9f), 120.0f },
    // 2: Blue Plastic (low shininess, high diffuse)
    { vec3(0.1f, 0.1f, 0.2f), vec3(0.1f, 0.1f, 0.7f), vec3(0.5f, 0.5f, 0.8f), 30.0f }
};

// --- Lights ---
PointLight worldLight;   // Moves on cylinder (world coordinates)
PointLight cameraLight;  // Camera coordinates

// --- Light Movement Parameters ---
float lightRadius = 4.0f;
float lightTheta = 0.0f;
float lightHeight = 2.0f;

// --- Load SMF File ---
bool loadSMF(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Failed to open model file: " << filename << endl;
        return false;
    }

    positions.clear();
    faces.clear();
    string line;
    while (getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        stringstream ss(line);
        char type;
        ss >> type;
        if (type == 'v') {
            float x, y, z;
            ss >> x >> y >> z;
            positions.push_back(vec3(x, y, z));
        }
        else if (type == 'f') {
            int a, b, c;
            ss >> a >> b >> c;
            a--; b--; c--;
            faces.push_back({ a, b, c });
        }
    }
    file.close();

    // --- Calculate Centroid ---
    centroid = vec3(0.0f);
    for (auto& p : positions) centroid += p;
    centroid /= (float)positions.size();

    // --- Average Normals (REQUIREMENT 1) ---
    vector<vec3> vertexNormals(positions.size(), vec3(0.0f));
    for (const auto& face : faces) {
        vec3 v0 = positions[face[0]] - centroid;
        vec3 v1 = positions[face[1]] - centroid;
        vec3 v2 = positions[face[2]] - centroid;
        vec3 normal = normalize(cross(v1 - v0, v2 - v0));
        vertexNormals[face[0]] += normal;
        vertexNormals[face[1]] += normal;
        vertexNormals[face[2]] += normal;
    }
    for (auto& n : vertexNormals) n = normalize(n);

    // --- Fill Vertices ---
    vertices.clear();
    for (const auto& face : faces) {
        for (int i = 0; i < 3; ++i) {
            int idx = face[i];
            vec3 pos = positions[idx] - centroid;
            vertices.push_back({ pos, vertexNormals[idx], vec3(1.0f) });
        }
    }

    cout << "Loaded: " << positions.size() << " vertices, " << faces.size() << " triangles" << endl;
    cout << "Centroid: (" << centroid.x << ", " << centroid.y << ", " << centroid.z << ")" << endl;
    return true;
}

// --- SHADERS ---

// GOURAUD: Lighting in Vertex Shader
const char* vertexShaderSourceGouraud = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
out vec3 FragPos;
out vec3 Normal;
out vec3 LightingColor;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};
struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform vec3 viewPos;
uniform Material material;
uniform PointLight lights[2];
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3 ambient = light.ambient * material.ambient;
    vec3 diffuse = light.diffuse * material.diffuse * diff;
    vec3 specular = light.specular * material.specular * spec;
    return ambient + diffuse + specular;
}
void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 result = vec3(0.0);
    for (int i = 0; i < 2; ++i)
        result += CalcPointLight(lights[i], norm, FragPos, viewDir);
    LightingColor = result;
}
)";

const char* fragmentShaderSourceGouraud = R"(
#version 330 core
in vec3 LightingColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(LightingColor, 1.0);
}
)";

// PHONG: Lighting in Fragment Shader
const char* vertexShaderSourcePhong = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
out vec3 FragPos;
out vec3 Normal;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* fragmentShaderSourcePhong = R"(
#version 330 core
in vec3 FragPos;
in vec3 Normal;
out vec4 FragColor;
uniform vec3 viewPos;
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};
struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform Material material;
uniform PointLight lights[2];
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3 ambient = light.ambient * material.ambient;
    vec3 diffuse = light.diffuse * material.diffuse * diff;
    vec3 specular = light.specular * material.specular * spec;
    return ambient + diffuse + specular;
}
void main() {
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 result = vec3(0.0);
    for (int i = 0; i < 2; ++i)
        result += CalcPointLight(lights[i], norm, FragPos, viewDir);
    FragColor = vec4(result, 1.0);
}
)";

// --- Shader Compilation ---
GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        cerr << "Shader compilation error:\n" << infoLog << endl;
        exit(-1);
    }
    return shader;
}

GLuint createProgram(const char* vs, const char* fs) {
    GLuint program = glCreateProgram();
    GLuint v = compileShader(GL_VERTEX_SHADER, vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    glAttachShader(program, v);
    glAttachShader(program, f);
    glLinkProgram(program);
    glDeleteShader(v);
    glDeleteShader(f);
    return program;
}

// --- Initialize Lights (REQUIREMENT 7) ---
void initLights() {
    // LIGHT 1: World coordinates (EXACT VALUES FROM ASSIGNMENT)
    worldLight.ambient = vec3(0.2f, 0.2f, 0.2f);
    worldLight.diffuse = vec3(0.6f, 0.6f, 0.6f);
    worldLight.specular = vec3(1.0f, 1.0f, 1.0f);

    // LIGHT 2: Camera coordinates
    cameraLight.ambient = vec3(0.1f, 0.1f, 0.15f);
    cameraLight.diffuse = vec3(0.8f, 0.8f, 0.9f);
    cameraLight.specular = vec3(1.0f, 1.0f, 1.0f);
}

void updateWorldLight() {
    worldLight.position.x = lightRadius * sin(lightTheta);
    worldLight.position.y = lightHeight;
    worldLight.position.z = lightRadius * cos(lightTheta);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <model.smf>" << endl;
        return 1;
    }

    if (!loadSMF(argv[1])) return 1;

    if (!glfwInit()) { cerr << "GLFW initialization failed" << endl; return -1; }
    GLFWwindow* window = glfwCreateWindow(1280, 720, "SMF Viewer - Phong & Gouraud Shading", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { cerr << "GLEW initialization failed" << endl; return -1; }

    glEnable(GL_DEPTH_TEST);

    // --- Create Shader Programs ---
    GLuint programGouraud = createProgram(vertexShaderSourceGouraud, fragmentShaderSourceGouraud);
    GLuint programPhong = createProgram(vertexShaderSourcePhong, fragmentShaderSourcePhong);
    GLuint currentProgram = programPhong;

    // --- VBO/VAO ---
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // --- Initialize ---
    initLights();
    updateWorldLight();
    currentMaterial = 0; // Start with exact material from assignment

    float camRadius = 5.0f, camTheta = 0.0f, camHeight = 1.0f;
    bool usePerspective = true;
    double lastTime = glfwGetTime();
    const float camSpeed = 2.0f;

    // --- Key Flags ---
    bool keyG = false, keyH = false;
    bool key1 = false, key2 = false, key3 = false;
    bool keyJ = false, keyL = false, keyI = false, keyK = false, keyU = false, keyN = false;

    // --- PRINT CONTROLS ---
    cout << "\n=== SMF VIEWER CONTROLS ===" << endl;
    cout << "CAMERA:" << endl;
    cout << "  W - Zoom In" << endl;
    cout << "  S - Zoom Out" << endl;
    cout << "  A - Rotate Left" << endl;
    cout << "  D - Rotate Right" << endl;
    cout << "  Q - Move Up" << endl;
    cout << "  E - Move Down" << endl;
    cout << "  P - Perspective Projection" << endl;
    cout << "  O - Orthographic Projection" << endl;
    cout << "\nSHADING:" << endl;
    cout << "  G - Gouraud Shading" << endl;
    cout << "  H - Phong Shading" << endl;
    cout << "\nMATERIALS:" << endl;
    cout << "  1 - Red Material (Exact from assignment)" << endl;
    cout << "  2 - Silver Metal" << endl;
    cout << "  3 - Blue Plastic" << endl;
    cout << "\nWORLD LIGHT (Cylinder around object):" << endl;
    cout << "  J - Rotate Light CCW" << endl;
    cout << "  L - Rotate Light CW" << endl;
    cout << "  I - Increase Light Height" << endl;
    cout << "  K - Decrease Light Height" << endl;
    cout << "  U - Increase Light Radius" << endl;
    cout << "  N - Decrease Light Radius" << endl;
    cout << "\n" << endl;
    cout << "=====================================\n" << endl;

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        float dt = (float)(currentTime - lastTime);
        lastTime = currentTime;

        // === CAMERA CONTROL ===
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camTheta += camSpeed * dt;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camTheta -= camSpeed * dt;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camRadius -= camSpeed * dt;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camRadius += camSpeed * dt;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) camHeight += camSpeed * dt;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) camHeight -= camSpeed * dt;
        if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) usePerspective = true;
        if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) usePerspective = false;

        // === WORLD LIGHT CONTROL (REQUIREMENT 8) ===
        if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS && !keyJ) { lightTheta += 0.1f; keyJ = true; }
        if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS && !keyL) { lightTheta -= 0.1f; keyL = true; }
        if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS && !keyI) { lightHeight += 0.1f; keyI = true; }
        if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS && !keyK) { lightHeight -= 0.1f; keyK = true; }
        if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS && !keyU) { lightRadius += 0.1f; keyU = true; }
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS && !keyN) { lightRadius -= 0.1f; keyN = true; }
        if (glfwGetKey(window, GLFW_KEY_J) == GLFW_RELEASE) keyJ = false;
        if (glfwGetKey(window, GLFW_KEY_L) == GLFW_RELEASE) keyL = false;
        if (glfwGetKey(window, GLFW_KEY_I) == GLFW_RELEASE) keyI = false;
        if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE) keyK = false;
        if (glfwGetKey(window, GLFW_KEY_U) == GLFW_RELEASE) keyU = false;
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_RELEASE) keyN = false;

        updateWorldLight();

        // 
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS && !keyG) {
            usePhongShading = false;
            currentProgram = programGouraud;
            keyG = true;
            cout << "Switched to GOURAUD Shading" << endl;
        }
        if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS && !keyH) {
            usePhongShading = true;
            currentProgram = programPhong;
            keyH = true;
            cout << "Switched to PHONG Shading" << endl;
        }
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE) keyG = false;
        if (glfwGetKey(window, GLFW_KEY_H) == GLFW_RELEASE) keyH = false;

        // === MATERIAL TOGGLE (REQUIREMENT 6) ===
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && !key1) { currentMaterial = 0; key1 = true; cout << "Material 1: Reeeed" << endl; }
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && !key2) { currentMaterial = 1; key2 = true; cout << "Material 2: Silver Metal" << endl; }
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && !key3) { currentMaterial = 2; key3 = true; cout << "Material 3: Blue Plastic" << endl; }
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_RELEASE) key1 = false;
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_RELEASE) key2 = false;
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_RELEASE) key3 = false;

        // === MATRICES ===
        vec3 cameraPos = vec3(camRadius * sin(camTheta), camHeight, camRadius * cos(camTheta));
        mat4 view = lookAt(cameraPos, vec3(0.0f), vec3(0.0f, 1.0f, 0.0f));
        mat4 projection = usePerspective ?
            perspective(radians(45.0f), 1280.0f / 720.0f, 0.1f, 100.0f) :
            ortho(-5.0f, 5.0f, -5.0f * 720.0f / 1280.0f, 5.0f * 720.0f / 1280.0f, 0.1f, 100.0f);
        mat4 model = scale(mat4(1.0f), vec3(0.5f));

        // === CAMERA LIGHT (REQUIREMENT 9) ===
        vec3 cameraLightWorldPos = cameraPos + vec3(0.5f, 0.5f, 1.0f);

        // === RENDER ===
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(currentProgram);

        glUniformMatrix4fv(glGetUniformLocation(currentProgram, "model"), 1, GL_FALSE, value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(currentProgram, "view"), 1, GL_FALSE, value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(currentProgram, "projection"), 1, GL_FALSE, value_ptr(projection));
        glUniform3fv(glGetUniformLocation(currentProgram, "viewPos"), 1, value_ptr(cameraPos));

        Material mat = materials[currentMaterial];
        glUniform3fv(glGetUniformLocation(currentProgram, "material.ambient"), 1, value_ptr(mat.ambient));
        glUniform3fv(glGetUniformLocation(currentProgram, "material.diffuse"), 1, value_ptr(mat.diffuse));
        glUniform3fv(glGetUniformLocation(currentProgram, "material.specular"), 1, value_ptr(mat.specular));
        glUniform1f(glGetUniformLocation(currentProgram, "material.shininess"), mat.shininess);

        // LIGHT 0: World (Cylinder)
        glUniform3fv(glGetUniformLocation(currentProgram, "lights[0].position"), 1, value_ptr(worldLight.position));
        glUniform3fv(glGetUniformLocation(currentProgram, "lights[0].ambient"), 1, value_ptr(worldLight.ambient));
        glUniform3fv(glGetUniformLocation(currentProgram, "lights[0].diffuse"), 1, value_ptr(worldLight.diffuse));
        glUniform3fv(glGetUniformLocation(currentProgram, "lights[0].specular"), 1, value_ptr(worldLight.specular));

        // LIGHT 1: Camera
        glUniform3fv(glGetUniformLocation(currentProgram, "lights[1].position"), 1, value_ptr(cameraLightWorldPos));
        glUniform3fv(glGetUniformLocation(currentProgram, "lights[1].ambient"), 1, value_ptr(cameraLight.ambient));
        glUniform3fv(glGetUniformLocation(currentProgram, "lights[1].diffuse"), 1, value_ptr(cameraLight.diffuse));
        glUniform3fv(glGetUniformLocation(currentProgram, "lights[1].specular"), 1, value_ptr(cameraLight.specular));

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertices.size());
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}