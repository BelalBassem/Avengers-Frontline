#include "game/game.h"
#include <glad.h>   
#include <glfw3.h>
#include <iostream>

int g_screenWidth = 800;
int g_screenHeight = 600;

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

    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;


}