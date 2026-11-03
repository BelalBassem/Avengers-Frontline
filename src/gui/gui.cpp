#include "game/game.h"
#include <glad.h>   
#include <glfw3.h>
#include <iostream>
#include <stdexcept>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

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
out vec2 vUV;

uniform mat4 u_Transform;

void main()
{
    gl_Position = u_Transform * vec4(aPos, 1.0);
    vColor = aColor;
    vUV = aPos.xy;
}
)";

const char* fragmentShaderSource = R"(
#version 410 core

in vec3 vColor;
in vec2 vUV;

out vec4 FragColor;

uniform vec4 u_Tint;
uniform bool u_UseTexture;
uniform sampler2D u_Texture;

void main()
{
    if (u_UseTexture) {
        FragColor = texture(u_Texture, vUV) * u_Tint;
    } else {
        FragColor = vec4(vColor, 1.0) * u_Tint;
    }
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

GLuint loadTexture(const char* path) {
    int width, height, channels;
    unsigned char* pixels = stbi_load(path, &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) {
        std::cerr << "Could not load: " << path << '\n';
        throw std::runtime_error("Image loading failed");
    }
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width, height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    stbi_image_free(pixels);
    return texture;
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

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void drawRectangle(float x, float y,float width, float height, float red, float green, float blue, GLuint texture) {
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
    glUniform1i(
        glGetUniformLocation(rectangleProgram, "u_UseTexture"),
        texture != 0
    );
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(
        glGetUniformLocation(rectangleProgram, "u_Texture"),
        0
    );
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
    GLuint mainMenu = loadTexture("src/gui/assets/mainMenu.png");



    Game game;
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
        if(game.getPhase() == 0){ //main menu (mazen)

            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            bool startHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 300 && mouseY <= 345;
            bool optionsHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 375 && mouseY <= 420;
            bool exitHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 450 && mouseY <= 495;

            drawRectangle(0,0,g_screenWidth, g_screenHeight, 1,1,1, mainMenu);
            drawRectangle(250, 230, 300, 300, 0, 0, 1, 0); 

            if (startHovered) {
                drawRectangle(280, 300, 240, 45, 1, 0, 0, 0); 
            } else {
                drawRectangle(280, 300, 240, 45, 0.2f, 0.6f, 1.0f, 0); 
            }

            if (optionsHovered) {
                drawRectangle(280, 375, 240, 45, 1, 0, 0, 0); 
            } else {
                drawRectangle(280, 375, 240, 45, 0.2f, 0.6f, 1.0f, 0); 
            }
            
            if (exitHovered) {
                drawRectangle(280, 450, 240, 45, 1, 0, 0, 0); 
            } else {
                drawRectangle(280, 450, 240, 45, 0.2f, 0.6f, 1.0f, 0); 
            }

            if (exitHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {

                glfwSetWindowShouldClose(window, true);
            }

            if (startHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
             game.startGame();
            }
           
        }
        if(game.getPhase() == 1){ //intro (azar)

        }
        if(game.getPhase() == 2){ //playing (belal)
            
        }
        if(game.getPhase() == 3){ //paused (karam)
            
        }
        if(game.getPhase() == 4){ //victory (mazen)

                double mouseX, mouseY;
                glfwGetCursorPos(window, &mouseX, &mouseY);
                bool mainMenuHovered = mouseX >= 50 && mouseX <= 350 && mouseY >= 500 && mouseY <= 560;
                bool restartHovered = mouseX >= 450 && mouseX <= 750 && mouseY >= 500 && mouseY <= 560;
              drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, mainMenu);
              if (mainMenuHovered) {
                  drawRectangle(50, 500, 300, 60, 1, 0, 0, 0);
              } else {
                  drawRectangle(50, 500, 300, 60, 0.2f, 0.6f, 1.0f, 0);
              }
              if (restartHovered) {
                  drawRectangle(450, 500, 300, 60, 1, 0, 0, 0);
              } else {
                  drawRectangle(450, 500, 300, 60, 0.2f, 0.6f, 1.0f, 0);
              }

              if(mainMenuHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
                game.mainMenu();
              }
                if(restartHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
                    game.restartGame();
                }   

        }
        if(game.getPhase() == 5){ //defeat (karam)
                 double mouseX, mouseY;
                glfwGetCursorPos(window, &mouseX, &mouseY);
                bool mainMenuHovered = mouseX >= 50 && mouseX <= 350 && mouseY >= 500 && mouseY <= 560;
                bool restartHovered = mouseX >= 450 && mouseX <= 750 && mouseY >= 500 && mouseY <= 560;
              drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, mainMenu);
              
              if (mainMenuHovered) {
                  drawRectangle(50, 500, 300, 60, 1, 0, 0, 0);
              } else {
                  drawRectangle(50, 500, 300, 60, 0.2f, 0.6f, 1.0f, 0);
              }
              if (restartHovered) {
                  drawRectangle(450, 500, 300, 60, 1, 0, 0, 0);
              } else {
                  drawRectangle(450, 500, 300, 60, 0.2f, 0.6f, 1.0f, 0);
              }

              if(mainMenuHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
                game.mainMenu();
              }
                if(restartHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
                    game.restartGame();
                }   

        }        
        /*STOP HERE*/
        glfwSwapBuffers(window);

    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
