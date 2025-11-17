#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <ctime>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const unsigned int WINDOW_WIDTH = 1200;
const unsigned int WINDOW_HEIGHT = 600;

float clockRotationX = 0.0f;
float clockRotationY = 0.0f;
float zoomLevel = 3.0f;
float rotationSpeed = 1.5f;
float zoomSpeed = 0.1f;

const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aNormal;
    
    out vec3 FragPos;
    out vec3 Normal;
    
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    
    void main()
    {
        FragPos = vec3(model * vec4(aPos, 1.0));
        Normal = mat3(transpose(inverse(model))) * aNormal;
        gl_Position = projection * view * vec4(FragPos, 1.0);
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    
    in vec3 FragPos;
    in vec3 Normal;
    
    uniform vec3 lightPos;
    uniform vec3 viewPos;
    uniform vec3 objectColor;
    uniform vec3 lightColor;
    uniform float shininess;
    
    void main()
    {
        float ambientStrength = 0.3;
        vec3 ambient = ambientStrength * lightColor;
        
        vec3 norm = normalize(Normal);
        vec3 lightDir = normalize(lightPos - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = diff * lightColor;
        
        float specularStrength = 0.5;
        vec3 viewDir = normalize(viewPos - FragPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
        vec3 specular = specularStrength * spec * lightColor;
        
        vec3 result = (ambient + diffuse + specular) * objectColor;
        FragColor = vec4(result, 1.0);
    }
)";

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        clockRotationX += rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        clockRotationX -= rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        clockRotationY += rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        clockRotationY -= rotationSpeed;


    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        zoomLevel -= zoomSpeed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        zoomLevel += zoomSpeed;


    if (zoomLevel < 1.0f) zoomLevel = 1.0f;
    if (zoomLevel > 10.0f) zoomLevel = 10.0f;

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        clockRotationX = 0.0f;
        clockRotationY = 0.0f;
        zoomLevel = 3.0f;
    }
}

unsigned int compileShaders()
{
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

glm::mat4 getViewMatrix() {
    return glm::lookAt(
        glm::vec3(0.0f, 0.0f, zoomLevel),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );
}

glm::mat4 getProjectionMatrix() {
    return glm::perspective(glm::radians(45.0f), (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 0.1f, 100.0f);
}

glm::mat4 getClockModelMatrix() {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::rotate(model, glm::radians(clockRotationX), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(clockRotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    return model;
}

void drawCylinder(float radius, float height, int segments, unsigned int shaderProgram,
    glm::mat4 model, float r, float g, float b, float shininess = 32.0f) {
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &model[0][0]);
    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), r, g, b);
    glUniform1f(glGetUniformLocation(shaderProgram, "shininess"), shininess);

    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    std::vector<float> normals;

    float halfHeight = height / 2.0f;

    for (int i = 0; i <= segments; i++) {
        float theta = 2.0f * M_PI * float(i) / float(segments);
        float x = cosf(theta);
        float y = sinf(theta);

        vertices.push_back(radius * x);
        vertices.push_back(radius * y);
        vertices.push_back(halfHeight);

        vertices.push_back(radius * x);
        vertices.push_back(radius * y);
        vertices.push_back(-halfHeight);

        normals.push_back(x);
        normals.push_back(y);
        normals.push_back(0.0f);

        normals.push_back(x);
        normals.push_back(y);
        normals.push_back(0.0f);
    }

    for (int i = 0; i < segments; i++) {
        int base = i * 2;
        indices.push_back(base);
        indices.push_back(base + 1);
        indices.push_back(base + 2);

        indices.push_back(base + 1);
        indices.push_back(base + 3);
        indices.push_back(base + 2);
    }

    unsigned int VAO, VBO, EBO, normalVBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glGenBuffers(1, &normalVBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, normalVBO);
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(float), normals.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &normalVBO);
}

void drawSphere(float radius, int sectors, int stacks, unsigned int shaderProgram,
    glm::mat4 model, float r, float g, float b, float shininess = 64.0f) {
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &model[0][0]);
    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), r, g, b);
    glUniform1f(glGetUniformLocation(shaderProgram, "shininess"), shininess);

    std::vector<float> vertices;
    std::vector<float> normals;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= stacks; ++i) {
        float phi = M_PI * float(i) / float(stacks);
        for (int j = 0; j <= sectors; ++j) {
            float theta = 2.0f * M_PI * float(j) / float(sectors);

            float x = radius * sinf(phi) * cosf(theta);
            float y = radius * sinf(phi) * sinf(theta);
            float z = radius * cosf(phi);

            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);

            float nx = x / radius;
            float ny = y / radius;
            float nz = z / radius;
            normals.push_back(nx);
            normals.push_back(ny);
            normals.push_back(nz);
        }
    }

    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < sectors; ++j) {
            int first = i * (sectors + 1) + j;
            int second = first + sectors + 1;

            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);

            indices.push_back(second);
            indices.push_back(second + 1);
            indices.push_back(first + 1);
        }
    }

    unsigned int VAO, VBO, EBO, normalVBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glGenBuffers(1, &normalVBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, normalVBO);
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(float), normals.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &normalVBO);
}

void drawClockFace(unsigned int shaderProgram, glm::mat4 model) {
    glUseProgram(shaderProgram);

    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    std::vector<float> normals;

    float radius = 0.8f;
    int segments = 64;

    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    normals.push_back(0.0f);
    normals.push_back(0.0f);
    normals.push_back(1.0f);

    for (int i = 0; i <= segments; i++) {
        float theta = 2.0f * M_PI * float(i) / float(segments);
        vertices.push_back(radius * cosf(theta));
        vertices.push_back(radius * sinf(theta));
        vertices.push_back(0.0f);
        normals.push_back(0.0f);
        normals.push_back(0.0f);
        normals.push_back(1.0f);
    }

    for (int i = 1; i <= segments; i++) {
        indices.push_back(0);
        indices.push_back(i);
        indices.push_back(i + 1);
    }

    unsigned int VAO, VBO, EBO, normalVBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glGenBuffers(1, &normalVBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, normalVBO);
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(float), normals.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &model[0][0]);
    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 0.95f, 0.95f, 0.98f);
    glUniform1f(glGetUniformLocation(shaderProgram, "shininess"), 128.0f);
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

    for (int i = 0; i < 12; i++) {
        float angle = 2.0f * M_PI * float(i) / 12.0f;
        float markLength = (i % 3 == 0) ? 0.12f : 0.06f;
        float markWidth = (i % 3 == 0) ? 0.02f : 0.01f;

        glm::mat4 markModel = glm::rotate(model, angle, glm::vec3(0.0f, 0.0f, 1.0f));
        markModel = glm::translate(markModel, glm::vec3(radius - markLength / 2, 0.0f, 0.01f));

        float markVertices[] = {
            -markWidth / 2, -markLength / 2, 0.0f, 0.0f, 0.0f, 1.0f,
             markWidth / 2, -markLength / 2, 0.0f, 0.0f, 0.0f, 1.0f,
             markWidth / 2,  markLength / 2, 0.0f, 0.0f, 0.0f, 1.0f,
            -markWidth / 2,  markLength / 2, 0.0f, 0.0f, 0.0f, 1.0f
        };

        unsigned int markIndices[] = { 0, 1, 2, 2, 3, 0 };

        unsigned int markVAO, markVBO, markEBO;
        glGenVertexArrays(1, &markVAO);
        glGenBuffers(1, &markVBO);
        glGenBuffers(1, &markEBO);

        glBindVertexArray(markVAO);

        glBindBuffer(GL_ARRAY_BUFFER, markVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(markVertices), markVertices, GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, markEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(markIndices), markIndices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &markModel[0][0]);
        glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 0.1f, 0.1f, 0.1f);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        glDeleteVertexArrays(1, &markVAO);
        glDeleteBuffers(1, &markVBO);
        glDeleteBuffers(1, &markEBO);
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &normalVBO);
}

void draw3DClockHand(float angle, float length, float width, float thickness,
    unsigned int shaderProgram, glm::mat4 model, float r, float g, float b) {
    glUseProgram(shaderProgram);

    float halfWidth = width / 2.0f;
    float halfThickness = thickness / 2.0f;

    float vertices[] = {
        -halfWidth, 0.0f, halfThickness,  0.0f, 0.0f, 1.0f,
         halfWidth, 0.0f, halfThickness,  0.0f, 0.0f, 1.0f,
         halfWidth, length, halfThickness, 0.0f, 0.0f, 1.0f,
        -halfWidth, length, halfThickness, 0.0f, 0.0f, 1.0f,

        -halfWidth, 0.0f, -halfThickness, 0.0f, 0.0f, -1.0f,
         halfWidth, 0.0f, -halfThickness, 0.0f, 0.0f, -1.0f,
         halfWidth, length, -halfThickness, 0.0f, 0.0f, -1.0f,
        -halfWidth, length, -halfThickness, 0.0f, 0.0f, -1.0f
    };
    unsigned int indices[] = {
        0, 1, 2, 2, 3, 0,
        4, 5, 6, 6, 7, 4,
        1, 5, 6, 6, 2, 1,
        0, 4, 7, 7, 3, 0,
        3, 2, 6, 6, 7, 3,
        0, 1, 5, 5, 4, 0
    };

    unsigned int VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glm::mat4 rotation = glm::rotate(model, angle, glm::vec3(0.0f, 0.0f, 1.0f));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &rotation[0][0]);
    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), r, g, b);
    glUniform1f(glGetUniformLocation(shaderProgram, "shininess"), 256.0f);

    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
}

void drawPendulum(unsigned int shaderProgram, glm::mat4 baseModel) {
    static float pendulumTime = 0.0f;
    pendulumTime += 0.005f;

    float pendulumAngle = 0.5f * sinf(2.0f * M_PI * pendulumTime / 4.0f);

    float pivotY = -0.9f;
    float pendulumLength = 1.2f;
    float ballRadius = 0.08f;

    glUseProgram(shaderProgram);

    glm::mat4 wireModel = baseModel;
    wireModel = glm::translate(wireModel, glm::vec3(0.0f, pivotY, 0.0f));
    wireModel = glm::rotate(wireModel, pendulumAngle, glm::vec3(0.0f, 0.0f, 1.0f));
    wireModel = glm::translate(wireModel, glm::vec3(0.0f, -pendulumLength / 2, 0.0f));

    drawCylinder(0.006f, pendulumLength, 12, shaderProgram, wireModel, 0.3f, 0.3f, 0.3f, 32.0f);

    float ballY = pivotY - pendulumLength;
    float ballX = pendulumLength * sinf(pendulumAngle);

    glm::mat4 ballModel = baseModel;
    ballModel = glm::translate(ballModel, glm::vec3(ballX, ballY, 0.0f));
    drawSphere(ballRadius, 16, 16, shaderProgram, ballModel, 0.8f, 0.1f, 0.1f, 128.0f);
}

void drawClockBase(unsigned int shaderProgram, glm::mat4 baseModel) {
    glUseProgram(shaderProgram);

    glm::mat4 baseModelFinal = baseModel;
    baseModelFinal = glm::translate(baseModelFinal, glm::vec3(0.0f, -1.0f, 0.0f));
    baseModelFinal = glm::scale(baseModelFinal, glm::vec3(1.0f, 0.1f, 0.6f));

    float baseVertices[] = {
        -0.5f, -0.5f, 0.25f,  0.0f, -1.0f, 0.0f,
         0.5f, -0.5f, 0.25f,  0.0f, -1.0f, 0.0f,
         0.5f,  0.5f, 0.25f,  0.0f, -1.0f, 0.0f,
        -0.5f,  0.5f, 0.25f,  0.0f, -1.0f, 0.0f,

        -0.5f, -0.5f, -0.25f, 0.0f, -1.0f, 0.0f,
         0.5f, -0.5f, -0.25f, 0.0f, -1.0f, 0.0f,
         0.5f,  0.5f, -0.25f, 0.0f, -1.0f, 0.0f,
        -0.5f,  0.5f, -0.25f, 0.0f, -1.0f, 0.0f
    };

    unsigned int indices[] = {
        3, 2, 6, 6, 7, 3,
        0, 1, 5, 5, 4, 0,
        0, 3, 7, 7, 4, 0,
        1, 2, 6, 6, 5, 1,
        0, 1, 2, 2, 3, 0,
        4, 5, 6, 6, 7, 4
    };

    unsigned int VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(baseVertices), baseVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &baseModelFinal[0][0]);
    glUniform3f(glGetUniformLocation(shaderProgram, "objectColor"), 0.3f, 0.2f, 0.1f);
    glUniform1f(glGetUniformLocation(shaderProgram, "shininess"), 32.0f);

    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
}

int main()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
        "Clock", NULL, NULL);
    if (!window)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    glEnable(GL_DEPTH_TEST);

    unsigned int shaderProgram = compileShaders();

    glm::vec3 lightPos(2.0f, 2.0f, 2.0f);
    glm::vec3 viewPos(0.0f, 0.0f, zoomLevel);

    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glm::mat4 view = getViewMatrix();
        glm::mat4 projection = getProjectionMatrix();
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, &view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, &projection[0][0]);


        viewPos = glm::vec3(0.0f, 0.0f, zoomLevel);
        glUniform3f(glGetUniformLocation(shaderProgram, "lightPos"), lightPos.x, lightPos.y, lightPos.z);
        glUniform3f(glGetUniformLocation(shaderProgram, "viewPos"), viewPos.x, viewPos.y, viewPos.z);
        glUniform3f(glGetUniformLocation(shaderProgram, "lightColor"), 1.0f, 1.0f, 1.0f);

        glm::mat4 clockBaseModel = getClockModelMatrix();

        drawClockBase(shaderProgram, clockBaseModel);

        glm::mat4 frameModel = clockBaseModel;
        frameModel = glm::translate(frameModel, glm::vec3(0.0f, 0.0f, 0.0f));
        drawCylinder(0.82f, 0.08f, 48, shaderProgram, frameModel, 0.7f, 0.5f, 0.3f, 64.0f);

        glm::mat4 clockFaceModel = clockBaseModel;
        clockFaceModel = glm::translate(clockFaceModel, glm::vec3(0.0f, 0.0f, 0.05f));
        drawClockFace(shaderProgram, clockFaceModel);

        time_t now = time(0);
        tm localTime;
        localtime_s(&localTime, &now);

        int hours = localTime.tm_hour;
        int minutes = localTime.tm_min;
        int seconds = localTime.tm_sec;

        float hourAngle = -M_PI / 6.0f * (hours % 12) - M_PI / 360.0f * minutes + M_PI / 2;
        float minuteAngle = -M_PI / 30.0f * minutes - M_PI / 1800.0f * seconds + M_PI / 2;
        float secondAngle = -M_PI / 30.0f * seconds + M_PI / 2;

        glm::mat4 handsModel = clockBaseModel;
        handsModel = glm::translate(handsModel, glm::vec3(0.0f, 0.0f, 0.06f));
        draw3DClockHand(hourAngle, 0.4f, 0.025f, 0.008f, shaderProgram, handsModel, 0.1f, 0.1f, 0.1f);
        draw3DClockHand(minuteAngle, 0.55f, 0.018f, 0.006f, shaderProgram, handsModel, 0.2f, 0.2f, 0.2f);
        draw3DClockHand(secondAngle, 0.65f, 0.008f, 0.004f, shaderProgram, handsModel, 0.8f, 0.1f, 0.1f);

        glm::mat4 centerModel = clockBaseModel;
        centerModel = glm::translate(centerModel, glm::vec3(0.0f, 0.0f, 0.07f));
        drawSphere(0.012f, 16, 16, shaderProgram, centerModel, 0.9f, 0.1f, 0.1f, 256.0f);

        drawPendulum(shaderProgram, clockBaseModel);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteProgram(shaderProgram);
    glfwTerminate();

    return 0;
}