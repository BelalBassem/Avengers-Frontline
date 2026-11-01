#include "game/game.h"
#include <glad.h>   
#include <glfw3.h>
#include <iostream>

int g_screenWidth = 800;
int g_screenHeight = 600;
GLuint rectangleVAO;
GLuint rectangleVBO;
GLuint rectangleProgram;

const char* vertexShaderSource = R"(
#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 vColor;

uniform mat4 u_Transform;

void main()
{
    gl_Position = u_Transform * vec4(aPos, 1.0);
    vColor = aColor;
}
)";

const char* fragmentShaderSource = R"(
#version 410 core

in vec3 vColor;

out vec4 FragColor;

uniform vec4 u_Tint;

void main()
{
    //FragColor = vec4(vColor, 1.0);
    FragColor = vec4(vColor, 1.0) * u_Tint;
}
)";

GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compile error ("
            << (type == GL_VERTEX_SHADER ? "vertex" : "fragment")
            << "):\n" << infoLog << std::endl;
    }
    return shader;
}

void setupRectangle(){
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    rectangleProgram = glCreateProgram();
    glAttachShader(rectangleProgram,vertexShader);
    glAttachShader(rectangleProgram, fragmentShader);
    glLinkProgram(rectangleProgram);

    float vertex[] = {
        0,0,0,1,1,1,
        0,1,0,1,1,1,
        1,1,0,1,1,1,
        0,0,0,1,1,1,
        1,1,0,1,1,1,
        1,0,0,1,1,1,
    };
    glGenVertexArrays(1, &rectangleVAO);
    glGenBuffers(1, &rectangleVBO);
    glBindVertexArray(rectangleVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rectangleVBO);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertex),vertex,GL_STATIC_DRAW);


    // Attribute 0: position, first three floats.
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        6 * sizeof(float), nullptr
    );
    glEnableVertexAttribArray(0);

    // Attribute 1: color, next three floats.
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        6 * sizeof(float),
        reinterpret_cast<void*>(3 * sizeof(float))
    );
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void drawRectangle(
    float x, float y,
    float width, float height,
    float red, float green, float blue
) {
    if (g_screenWidth <= 0 || g_screenHeight <= 0) {
        return;
    }

    float screenWidth = static_cast<float>(g_screenWidth);
    float screenHeight = static_cast<float>(g_screenHeight);

    // Each group below is one column of the matrix.
    float transform[] = {
        2.0f * width / screenWidth, 0, 0, 0,
        0, -2.0f * height / screenHeight, 0, 0,
        0, 0, 1, 0,
        2.0f * x / screenWidth - 1.0f,
        1.0f - 2.0f * y / screenHeight,
        0, 1
    };

    // Select your shaders.
    glUseProgram(rectangleProgram);

    // Find the uniforms declared in those shaders.
    GLint transformLocation =
        glGetUniformLocation(rectangleProgram, "u_Transform");

    GLint tintLocation =
        glGetUniformLocation(rectangleProgram, "u_Tint");

    // Send the transformation and color to the shaders.
    glUniformMatrix4fv(
        transformLocation, 1, GL_FALSE, transform
    );
    glUniform4f(tintLocation, red, green, blue, 1.0f);

    // Select the vertex data configuration and draw two triangles.
    glBindVertexArray(rectangleVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

int main(){
    if(!glfwInit()){
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(g_screenWidth, g_screenHeight, "Avengers: smth smth" , nullptr, nullptr);
    if(!window){
        std::cout << "Failed to create window";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }
    setupRectangle();




    Game game;
    game.startGame();
    double prev = glfwGetTime();
    double curr = -1;
    double delta = -1;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        curr = glfwGetTime();
        delta = curr - prev;
        prev = curr;
        game.update(delta);
        glClearColor(0.08f, 0.10f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        /*DRAW THE GAME BASED ON THE LOGIC OF game OBJECT*/
        drawRectangle(100, 100, 200, 80, 1.0f, 0.5f, 0.0f);
        drawRectangle(100, 220, 200, 80, 0.2f, 0.5f, 1.0f);
        /*STOP HERE*/


        glfwSwapBuffers(window);

    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;


}
