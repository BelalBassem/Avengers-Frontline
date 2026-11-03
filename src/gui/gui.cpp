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

void drawRectangle(float x, float y,float width, float height, float red, float green, float blue, GLuint texture, float alpha = 1) {
    if (g_screenWidth <= 0 || g_screenHeight <= 0) {
        return;
    }

    float screenWidth = static_cast<float>(g_screenWidth);
    float screenHeight = static_cast<float>(g_screenHeight);

    // Each group below is one column of the matrix.
    float transform[] = {
        2 * width / screenWidth, 0, 0, 0,
        0, -2 * height / screenHeight, 0, 0,
        0, 0, 1, 0,
        2 * x / screenWidth - 1,
        1 - 2 * y / screenHeight,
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
    glUniform4f(tintLocation, red, green, blue, alpha);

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
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setupRectangle();
    GLuint mainMenu = loadTexture("src/gui/assets/mainMenu.png");
    GLuint battleArena = loadTexture("src/gui/assets/playingField.png");


    Game game;
    double prev = glfwGetTime();
    double curr = -1;
    double delta = -1;
    bool escapeButton = false;
    bool upButton = false;
    bool downButton = false;
    bool leftClick = false;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        curr = glfwGetTime();
        delta = curr - prev;
        prev = curr;
        game.update(delta);
        glClearColor(0.08, 0.10, 0.15, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        /*frame updates tet3mel hena*/
        if(game.getPhase() == 0){ //main menu (mazen)

            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            bool startHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 300 && mouseY <= 345;
            bool optionsHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 375 && mouseY <= 420;
            bool exitHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 450 && mouseY <= 495;

            drawRectangle(0,0,g_screenWidth, g_screenHeight, 1,1,1, mainMenu, 1);
            drawRectangle(250, 230, 300, 300, 0, 0, 1, 0, 1); 

            if (startHovered) {
                drawRectangle(280, 300, 240, 45, 1, 0, 0, 0, 1); 
            } else {
                drawRectangle(280, 300, 240, 45, 0.2, 0.6, 1, 0, 1); 
            }

            if (optionsHovered) {
                drawRectangle(280, 375, 240, 45, 1, 0, 0, 0, 1); 
            } else {
                drawRectangle(280, 375, 240, 45, 0.2, 0.6, 1, 0, 1); 
            }
            
            if (exitHovered) {
                drawRectangle(280, 450, 240, 45, 1, 0, 0, 0, 1); 
            } else {
                drawRectangle(280, 450, 240, 45, 0.2, 0.6, 1, 0, 1); 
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
            bool escapePressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
            bool upPressed = glfwGetKey(window , GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
            bool downPressed = glfwGetKey(window , GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
            bool leftPressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            if(escapePressed && !escapeButton){
                game.pauseGame();
            }
            escapeButton = escapePressed;

            if(upPressed && !upButton){
                for (int index : game.getSelectedLanes()) {
                    game.getLane(index).jumpPlayers();
                }
            }
            upButton = upPressed;

            if(downPressed && !downButton){
                for (int index : game.getSelectedLanes()) {
                    game.getLane(index).duckPlayers();
                }
            }
            downButton = downPressed;
            
            drawRectangle(0,0,g_screenWidth, g_screenHeight, 1,1,1, battleArena, 1.0);
            double mouseX,mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);

            bool meleeHovered = mouseX >= 20 && mouseX <= 100 && mouseY >= 20 && mouseY <= 110;
            bool rangeHovered = mouseX >= 110 && mouseX <= 190 && mouseY >= 20 && mouseY <= 110;
            bool defenseHovered = mouseX >= 200 && mouseX <= 280 && mouseY >= 20 && mouseY <= 110;

            if (game.isUnlocked(0)) {
                if (meleeHovered) {
                    drawRectangle(15, 15, 90, 100, 0, 1, 0, 0, 1);
                    if (leftPressed && !leftClick) {
                        game.placePlayer(0);
                    }
                }
                else {
                    drawRectangle(20, 20, 80, 90, 0, 1, 0, 0, 1);
                }
            }
            else {
                drawRectangle(20, 20, 80, 90, 0.4, 0.4, 0.4, 0, 1);
            }

            if (game.isUnlocked(1)) {
                if (rangeHovered) {
                    drawRectangle(105, 15, 90, 100, 1, 0, 0, 0, 1);
                    if (leftPressed && !leftClick) {
                        game.placePlayer(1);
                    }
                }
                else {
                    drawRectangle(110, 20, 80, 90, 1, 0, 0, 0, 1);
                }
            }
            else {
                drawRectangle(110, 20, 80, 90, 0.4, 0.4, 0.4, 0, 1);
            }

            if (game.isUnlocked(2)) {
                if (defenseHovered) {
                    drawRectangle(195, 15, 90, 100, 0, 0, 1, 0, 1);
                    if (leftPressed && !leftClick) {
                        game.placePlayer(2);
                    }
                }
                else {
                    drawRectangle(200, 20, 80, 90, 0, 0, 1, 0, 1);
                }
            }
            else {
                drawRectangle(200, 20, 80, 90, 0.4, 0.4, 0.4, 0, 1);
            }

            for(int i = 0 ; i <= 2; i++){
                Lane x = game.getLane(i);

                float laneY = 175 + i * 110;
                bool laneHovered = (mouseX >= 150) && (mouseX <= 735) && (mouseY >= laneY) && (mouseY <= laneY + 100);
                if (laneHovered && leftPressed && !leftClick) {
                    game.selectLane(i);
                }
                bool laneSelected = false;
                for (int index : game.getSelectedLanes()) {
                    if (index == i) {
                        laneSelected = true;
                        break;
                    }
                }
                if (laneSelected) {
                    drawRectangle(150, laneY, 585, 100, 0.2, 0.6, 1, 0, 0.35);
                }
                else if (laneHovered) {
                    drawRectangle(150, laneY, 585, 100, 1, 1, 1, 0, 0.2);
                }

                drawRectangle(150,175 + i * 110,585,100,0,0,0,0, 0.0);
                for(Melee m : x.melee){
                    float width = 20;
                    float height = 40;
                    if(m.getDucking()){
                        height = 20;
                    }
                    drawRectangle((150+(m.getPosition() / 1000)*(585)),(245 + i * 110) - height - (m.getJumping() ? 25 : 0) ,width,height,0,1,0,0, 1);
                }
                for(Range r: x.range){
                    float width = 20;
                    float height = 40;
                    if(r.getDucking()){
                        height = 20;
                    }
                    drawRectangle((150+(r.getPosition() / 1000)*(585)),(245 + i * 110) - height - (r.getJumping() ? 25 : 0),width,height,1,0,0,0, 1);
                }
                for(Defense d: x.defense){
                    float width = 20;
                    float height = 40;
                    drawRectangle((150+(d.getPosition() / 1000)*(585)),(245 + i * 110) - height,width,height,0,0,1,0, 1);
                }
                for(enemyUpper e: x.enemyUpper){
                    float width = 20;
                    float height = 40;
                    drawRectangle((150+(e.getPosition() / 1000)*(585)),(245 + i * 110) - height,width,height,1,1,0,0, 1);
                }
                for(enemyLower e: x.enemyLower){
                    float width = 20;
                    float height = 40;
                    drawRectangle((150+(e.getPosition() / 1000)*(585)),(245 + i * 110) - height,width,height,0,1,1,0, 1);
                }
                for(enemyMelee e: x.enemyMelee){
                    float width = 20;
                    float height = 40;
                    drawRectangle((150+(e.getPosition() / 1000)*(585)),(245 + i * 110) - height,width,height,1,0,1,0, 1);
                }
                for (Collectible c : x.collectibles) {
                    float width = 12;
                    float height = 12;
                    drawRectangle(150 + (c.getPosition() / 1000) * 585,(245 + i * 110) - height,width,height,1,0.8,0,0, 1);
                }
                for (Projectile p : x.projectiles) {
                    if (!p.isActive()) {
                        continue;
                    }
                    float width = 10;
                    float height = 4;
                    float y = 235 + i * 110;
                    if (p.getHeight()) {
                        y = 215 + i * 110;
                    }
                    drawRectangle(150 + (p.getPosition() / 1000) * 585,y,width, height,1,1,1,0, 1);
                }
            }
            leftClick = leftPressed;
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
        /*STOP*/

        glfwSwapBuffers(window);

    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
