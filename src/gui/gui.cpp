#include "game/game.h"
#include <glad.h>
#include <glfw3.h>
#include <iostream>
#include <stdexcept>
#include <cmath>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <string>
#include "stb_easy_font.h"

int g_screenWidth = 800;
int g_screenHeight = 600;
GLuint rectangleVAO;
GLuint rectangleVBO;
GLuint rectangleProgram;

const char *vertexShaderSource = R"(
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

const char *fragmentShaderSource = R"(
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

GLuint compileShader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compile error ("
                  << (type == GL_VERTEX_SHADER ? "vertex" : "fragment")
                  << "):\n"
                  << infoLog << std::endl;
    }
    return shader;
}

GLuint loadTexture(const char *path, int sourceY = 0, int sourceHeight = 0)
{
    int width, height, channels;
    unsigned char *pixels = stbi_load(path, &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels)
    {
        std::cerr << "Could not load: " << path << '\n';
        throw std::runtime_error("Image loading failed");
    }
    if (sourceHeight == 0)
    {
        sourceHeight = height;
    }
    if (sourceY < 0 || sourceHeight <= 0 || sourceY + sourceHeight > height)
    {
        stbi_image_free(pixels);
        throw std::runtime_error("Invalid texture region");
    }
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // A source region lets the banner use just the printed strip of its image.
    glPixelStorei(GL_UNPACK_ROW_LENGTH, width);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, sourceHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels + sourceY * width * 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    stbi_image_free(pixels);
    return texture;
}

// Karam
const float FRAME_TIME = 1.0f;

struct Sprite
{
    GLuint texture = 0;
    float width = 0;
    float height = 0;
};

Sprite loadSprite(const std::string &path)
{
    int w, h, channels;
    stbi_info(path.c_str(), &w, &h, &channels); // reads only the image size
    Sprite sprite;
    sprite.texture = loadTexture(path.c_str());
    sprite.width = (float)w;
    sprite.height = (float)h;
    return sprite;
}
//
void setupRectangle()
{
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    rectangleProgram = glCreateProgram();
    glAttachShader(rectangleProgram, vertexShader);
    glAttachShader(rectangleProgram, fragmentShader);
    glLinkProgram(rectangleProgram);

    float vertex[] = {
        0,
        0,
        0,
        1,
        1,
        1,
        0,
        1,
        0,
        1,
        1,
        1,
        1,
        1,
        0,
        1,
        1,
        1,
        0,
        0,
        0,
        1,
        1,
        1,
        1,
        1,
        0,
        1,
        1,
        1,
        1,
        0,
        0,
        1,
        1,
        1,
    };
    glGenVertexArrays(1, &rectangleVAO);
    glGenBuffers(1, &rectangleVBO);
    glBindVertexArray(rectangleVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rectangleVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex), vertex, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void drawRectangle(float x, float y, float width, float height, float red, float green, float blue, GLuint texture, float alpha = 1, float angleDegrees = 0)
{
    if (g_screenWidth <= 0 || g_screenHeight <= 0)
    {
        return;
    }

    float screenWidth = static_cast<float>(g_screenWidth);
    float screenHeight = static_cast<float>(g_screenHeight);
    float radians = angleDegrees * 3.14159265 / 180;
    float cosine = std::cos(radians);
    float sine = std::sin(radians);
    float originX = x + width / 2 - cosine * width / 2 + sine * height / 2;
    float originY = y + height / 2 - sine * width / 2 - cosine * height / 2;

    float transform[] = {
        2 * cosine * width / screenWidth, -2 * sine * width / screenHeight, 0, 0,
        -2 * sine * height / screenWidth, -2 * cosine * height / screenHeight, 0, 0,
        0, 0, 1, 0,
        2 * originX / screenWidth - 1,
        1 - 2 * originY / screenHeight,
        0, 1};

    // Select your shaders.
    glUseProgram(rectangleProgram);
    glUniform1i(
        glGetUniformLocation(rectangleProgram, "u_UseTexture"),
        texture != 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(
        glGetUniformLocation(rectangleProgram, "u_Texture"),
        0);
    // Find the uniforms declared in those shaders.
    GLint transformLocation =
        glGetUniformLocation(rectangleProgram, "u_Transform");

    GLint tintLocation =
        glGetUniformLocation(rectangleProgram, "u_Tint");

    // Send the transformation and color to the shaders.
    glUniformMatrix4fv(
        transformLocation, 1, GL_FALSE, transform);
    glUniform4f(tintLocation, red, green, blue, alpha);

    // Select the vertex data configuration and draw two triangles.
    glBindVertexArray(rectangleVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

// The vertex format produced by stb_easy_font.
struct TextVertex
{
    float x, y, z;
    unsigned char color[4];
};

void drawText(std::string text, float x, float y, float scale, float red, float green, float blue)
{
    if (text.empty() || scale <= 0)
    {
        return;
    }

    TextVertex vertices[4096];

    int quadCount = stb_easy_font_print(0, 0, text.data(), nullptr, vertices, sizeof(vertices));

    for (int i = 0; i < quadCount; i++)
    {
        const TextVertex &topLeft = vertices[i * 4];
        const TextVertex &bottomRight = vertices[i * 4 + 2];

        drawRectangle(
            x + topLeft.x * scale,
            y + topLeft.y * scale,
            (bottomRight.x - topLeft.x) * scale,
            (bottomRight.y - topLeft.y) * scale,
            red, green, blue,
            0, 1);
    }
}

void drawTextInRectangle(std::string text, float x, float y, float width, float height, float scale, float red, float green, float blue)
{
    float textWidth =
        stb_easy_font_width(text.data()) * scale;

    float textHeight =
        stb_easy_font_height(text.data()) * scale;

    drawText(text, x + (width - textWidth) / 2, y + (height - textHeight) / 2, scale, red, green, blue);
}

int main()
{
    if (!glfwInit())
    {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(g_screenWidth, g_screenHeight, "Avengers: smth smth", nullptr, nullptr);
    if (!window)
    {
        std::cout << "Failed to create window";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setupRectangle();
    GLuint mainMenu = loadTexture("src/gui/assets/mainMenu.png");
    GLuint battleArena = loadTexture("src/gui/assets/playingField.png");
    GLuint creditToken = loadTexture("src/gui/assets/credit_token.png");
    // Environment textures are loaded once, then reused every frame.
    GLuint arcReactor = loadTexture("src/gui/assets/environment/arc_reactor_cutout.png");
    GLuint avengersBanner = loadTexture("src/gui/assets/environment/avengers_banner_source.jpg", 216, 170);
    GLuint ultronDecoration = loadTexture("src/gui/assets/environment/ultron_cutout.png");
    GLuint captainShield = loadTexture("src/gui/assets/environment/captain_shield_cutout.png");
    GLuint mjolnir = loadTexture("src/gui/assets/environment/mjolnir_cutout.png");
    GLuint ironManHelmet = loadTexture("src/gui/assets/environment/iron_man_helmet_cutout.png");
    GLuint tesseract = loadTexture("src/gui/assets/environment/tesseract_cutout.png");
    GLuint pauseScreen = loadTexture("src/gui/assets/pauseScreen.png");
    // Melee hero
    const std::string meleeDir = "src/gui/assets/characters/captain_america/";
    Sprite meleeWalk[4] = {
        loadSprite(meleeDir + "walk_1.png"), loadSprite(meleeDir + "walk_2.png"),
        loadSprite(meleeDir + "walk_3.png"), loadSprite(meleeDir + "walk_4.png")};
    Sprite meleeAttack[3] = {
        loadSprite(meleeDir + "attack_1.png"), loadSprite(meleeDir + "attack_2.png"),
        loadSprite(meleeDir + "attack_3.png")};
    Sprite meleeJump = loadSprite(meleeDir + "jump_1.png");
    Sprite meleeDuck = loadSprite(meleeDir + "duck_1.png");

    const std::string defenseDir = "src/gui/assets/characters/hulk/";
    Sprite defenseIdle = loadSprite(defenseDir + "idle_1.png");
    Sprite defenseAttack = loadSprite(defenseDir + "attack_1.png");

    // Ranged, karam
    const std::string rangeDir = "src/gui/assets/characters/iron_man/";
    Sprite rangeWalk[4] = {
        loadSprite(rangeDir + "walk_1.png"), loadSprite(rangeDir + "walk_2.png"),
        loadSprite(rangeDir + "walk_3.png"), loadSprite(rangeDir + "walk_4.png")};
    Sprite rangeAttack[4] = {
        loadSprite(rangeDir + "attack_1.png"), loadSprite(rangeDir + "attack_2.png"),
        loadSprite(rangeDir + "attack_3.png"), loadSprite(rangeDir + "attack_4.png")};
    Sprite rangeJump = loadSprite(rangeDir + "jump_1.png");
    Sprite rangeDuck = loadSprite(rangeDir + "duck_1.png");

    const std::string enemyLowerDir = "src/gui/assets/characters/doombot/";
    Sprite enemyLowerWalk[1] = {loadSprite(enemyLowerDir + "walk_1.png")};
    Sprite enemyLowerShoot[2] = {
        loadSprite(enemyLowerDir + "attack_low_1.png"), loadSprite(enemyLowerDir + "attack_low_2.png")};

    const std::string enemyUpperDir = "src/gui/assets/characters/magneto/";
    Sprite enemyUpperWalk[1] = {loadSprite(enemyUpperDir + "float_1.png")};
    Sprite enemyUpperShoot[4] = {
        loadSprite(enemyUpperDir + "attack_1.png"), loadSprite(enemyUpperDir + "attack_2.png"),
        loadSprite(enemyUpperDir + "attack_3.png"), loadSprite(enemyUpperDir + "attack_4.png")};

    const std::string enemyMeleeDir = "src/gui/assets/characters/thanos/";
    Sprite enemyMeleeWalk[2] = {
        loadSprite(enemyMeleeDir + "walk_1.png"), loadSprite(enemyMeleeDir + "walk_2.png")};
    Sprite enemyMeleeAttack[3] = {
        loadSprite(enemyMeleeDir + "attack_1.png"), loadSprite(enemyMeleeDir + "attack_2.png"),
        loadSprite(enemyMeleeDir + "attack_3.png")};

    Game game;
    double prev = glfwGetTime();
    double curr = -1;
    double delta = -1;
    bool escapeButton = false;
    bool upButton = false;
    bool downButton = false;
    bool leftClick = false;
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        curr = glfwGetTime();
        delta = curr - prev;
        prev = curr;
        game.update(delta);
        glClearColor(0.08, 0.10, 0.15, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        /*frame updates tet3mel hena*/
        if (game.getPhase() == 0)
        { // main menu (mazen)

            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            bool startHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 300 && mouseY <= 345;
            bool optionsHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 375 && mouseY <= 420;
            bool exitHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 450 && mouseY <= 495;

            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, mainMenu, 1);
            drawRectangle(250, 230, 300, 300, 0, 0, 1, 0, 1);

            if (startHovered)
            {
                drawRectangle(280, 300, 240, 45, 1, 0, 0, 0, 1);
            }
            else
            {
                drawRectangle(280, 300, 240, 45, 0.2, 0.6, 1, 0, 1);
            }
            drawTextInRectangle("Start", 280, 300, 240, 45, 2, 0, 0, 0);

            if (optionsHovered)
            {
                drawRectangle(280, 375, 240, 45, 1, 0, 0, 0, 1);
            }
            else
            {
                drawRectangle(280, 375, 240, 45, 0.2, 0.6, 1, 0, 1);
            }
            drawTextInRectangle("Options", 280, 375, 240, 45, 2, 0, 0, 0);

            if (exitHovered)
            {
                drawRectangle(280, 450, 240, 45, 1, 0, 0, 0, 1);
            }
            else
            {
                drawRectangle(280, 450, 240, 45, 0.2, 0.6, 1, 0, 1);
            }
            drawTextInRectangle("Exit", 280, 450, 240, 45, 2, 0, 0, 0);

            if (exitHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
            {
                glfwSetWindowShouldClose(window, true);
            }

            if (startHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
            {
                game.startGame();
            }
        }

        if (game.getPhase() == 1)
        { // intro (azar)
        }

        if (game.getPhase() == 2)
        { // playing (belal)
            bool escapePressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
            bool upPressed = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
            bool downPressed = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
            bool leftPressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            if (escapePressed && !escapeButton)
            {
                game.pauseGame();
            }
            escapeButton = escapePressed;

            if (upPressed && !upButton)
            {
                for (int index : game.getSelectedLanes())
                {
                    game.getLane(index).jumpPlayers();
                }
            }
            upButton = upPressed;

            if (downPressed && !downButton)
            {
                for (int index : game.getSelectedLanes())
                {
                    game.getLane(index).duckPlayers();
                }
            }
            downButton = downPressed;

            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, battleArena, 1.0);
            // Environmental decorations, drawn behind the HUD and game objects.
            drawRectangle(0, 190, 130, 74, 1, 1, 1, arcReactor, 1);
            drawRectangle(160, 113, 210, 59.5, 1, 1, 1, avengersBanner, 1);
            drawRectangle(710, 470, 52, 79.2, 1, 1, 1, ultronDecoration, 1, 65);
            drawRectangle(350, 485, 52, 34, 1, 1, 1, captainShield, 1, -12);
            drawRectangle(490, 540, 78, 40.6, 1, 1, 1, mjolnir, 1, -8);
            drawRectangle(215, 531, 34, 54.8, 1, 1, 1, ironManHelmet, 1, -10);
            drawRectangle(642, 529, 45, 40.2, 1, 1, 1, tesseract, 1);
            // Gameplay HUD.
            drawRectangle(g_screenWidth - 420, 20, 150, 45, 0.2, 0.6, 1, 0, 1);
            drawTextInRectangle("Wave " + std::to_string(game.getWave()) + "/3", g_screenWidth - 420, 20, 150, 45, 2, 0, 0, 0);
            drawRectangle(g_screenWidth - 260, 20, 240, 45, 0.2, 0.6, 1, 0, 1);
            drawRectangle(g_screenWidth - 250, 29, 32, 26.5, 1, 1, 1, creditToken, 1);
            drawTextInRectangle("Credits: " + std::to_string(game.getMoney()), g_screenWidth - 210, 20, 180, 45, 2, 0, 0, 0);
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);

            bool meleeHovered = mouseX >= 20 && mouseX <= 100 && mouseY >= 20 && mouseY <= 110;
            bool rangeHovered = mouseX >= 110 && mouseX <= 190 && mouseY >= 20 && mouseY <= 110;
            bool defenseHovered = mouseX >= 200 && mouseX <= 280 && mouseY >= 20 && mouseY <= 110;

            if (game.isUnlocked(0))
            {
                if (meleeHovered)
                {
                    drawRectangle(15, 15, 90, 100, 0, 1, 0, 0, 1);
                    if (leftPressed && !leftClick)
                    {
                        game.placePlayer(0);
                    }
                }
                else
                {
                    drawRectangle(20, 20, 80, 90, 0, 1, 0, 0, 1);
                }
            }
            else
            {
                drawRectangle(20, 20, 80, 90, 0.4, 0.4, 0.4, 0, 1);
            }
            drawTextInRectangle("Melee", 20, 20, 80, 90, 1.5, 0, 0, 0);

            if (game.isUnlocked(1))
            {
                if (rangeHovered)
                {
                    drawRectangle(105, 15, 90, 100, 1, 0, 0, 0, 1);
                    if (leftPressed && !leftClick)
                    {
                        game.placePlayer(1);
                    }
                }
                else
                {
                    drawRectangle(110, 20, 80, 90, 1, 0, 0, 0, 1);
                }
            }
            else
            {
                drawRectangle(110, 20, 80, 90, 0.4, 0.4, 0.4, 0, 1);
            }
            drawTextInRectangle("Ranged", 110, 20, 80, 90, 1.5, 0, 0, 0);

            if (game.isUnlocked(2))
            {
                if (defenseHovered)
                {
                    drawRectangle(195, 15, 90, 100, 0, 0, 1, 0, 1);
                    if (leftPressed && !leftClick)
                    {
                        game.placePlayer(2);
                    }
                }
                else
                {
                    drawRectangle(200, 20, 80, 90, 0, 0, 1, 0, 1);
                }
            }
            else
            {
                drawRectangle(200, 20, 80, 90, 0.4, 0.4, 0.4, 0, 1);
            }
            drawTextInRectangle("Defense", 200, 20, 80, 90, 1.5, 0, 0, 0);

            for (int i = 0; i <= 2; i++)
            {
                Lane x = game.getLane(i);

                float laneY = 175 + i * 110;
                bool laneHovered = (mouseX >= 150) && (mouseX <= 735) && (mouseY >= laneY) && (mouseY <= laneY + 100);
                if (laneHovered && leftPressed && !leftClick)
                {
                    game.selectLane(i);
                }
                bool laneSelected = false;
                for (int index : game.getSelectedLanes())
                {
                    if (index == i)
                    {
                        laneSelected = true;
                        break;
                    }
                }
                if (laneSelected)
                {
                    drawRectangle(150, laneY, 585, 100, 0.2, 0.6, 1, 0, 0.35);
                }
                else if (laneHovered)
                {
                    drawRectangle(150, laneY, 585, 100, 1, 1, 1, 0, 0.2);
                }

                drawRectangle(150, 175 + i * 110, 585, 100, 0, 0, 0, 0, 0.0);
                // Karam
                int tick = int(glfwGetTime() / FRAME_TIME);
                for (Melee m : x.melee)
                {

                    Sprite frame;

                    if (m.getJumping())
                        frame = meleeJump;
                    else if (m.getDucking())
                        frame = meleeDuck;
                    else if (m.getBlocked())
                        frame = meleeAttack[tick % 3];
                    else
                        frame = meleeWalk[tick % 4];

                    float scale = 0.62f;
                    float w = frame.width * scale;
                    float h = frame.height * scale;

                    float left = 150 + (m.getPosition() / 1000.0f) * 585;
                    float top = 255 + i * 110 - h;

                    if (m.getJumping())
                        top -= 25;

                    float health = m.getHealth() / 5.0f;
                    float color = 0.3f + 0.7f * health;

                    drawRectangle(left, top, w, h, 1, color, color, frame.texture, 1);

                    drawTextInRectangle(std::to_string(m.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                float ironNow = glfwGetTime();

                for (Range r : x.range)
                {
                    int shotFrame = -1;

                    for (Projectile p : x.projectiles)
                    {
                        float distance = p.getPosition() - r.getPosition();

                        if (p.isActive() && p.getVelocity() > 0 &&
                            distance >= 0 && distance < 80)
                        {
                            shotFrame = int(distance / 20);
                        }
                    }

                    Sprite frame;

                    if (r.getJumping())
                        frame = rangeJump;
                    else if (r.getDucking())
                        frame = rangeDuck;
                    else if (shotFrame >= 0)
                        frame = rangeAttack[shotFrame];
                    else if (r.getBlocked())
                        frame = rangeAttack[int(ironNow / 0.2f) % 4];
                    else
                        frame = rangeWalk[(int(ironNow / 0.15f) + i * 2) % 4];

                    float scale = 0.7f;
                    float w = frame.width * scale;
                    float h = frame.height * scale;

                    float left = 150 + (r.getPosition() / 1000.0f) * 585;
                    float top = 245 + i * 110 - h;

                    if (r.getJumping())
                        top -= 25;

                    float health = r.getHealth() / 5.0f;
                    float color = 0.3f + 0.7f * health;

                    drawRectangle(left, top, w, h, 1, color, color, frame.texture, 1);

                    drawTextInRectangle(std::to_string(r.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }

                int hulkTick = int(glfwGetTime() / 0.4f);
                for (Defense d : x.defense)
                {
                    bool underAttack = false;

                    for (enemyUpper e : x.enemyUpper)
                        if (std::abs(e.getPosition() - d.getPosition()) <= 44.01f)
                            underAttack = true;

                    for (enemyLower e : x.enemyLower)
                        if (std::abs(e.getPosition() - d.getPosition()) <= 44.01f)
                            underAttack = true;

                    for (enemyMelee e : x.enemyMelee)
                        if (std::abs(e.getPosition() - d.getPosition()) <= 44.01f)
                            underAttack = true;

                    Sprite frame = defenseIdle;

                    if (underAttack && hulkTick % 2 == 0)
                        frame = defenseAttack;

                    float scale = 0.7f;
                    float w = frame.width * scale;
                    float h = frame.height * scale;

                    float left = 150 + (d.getPosition() / 1000.0f) * 585;
                    float top = 245 + i * 110 - h;

                    float health = d.getHealth() / 7.0f;
                    float color = 0.3f + 0.7f * health;

                    drawRectangle(left, top, w, h, 1, color, color, frame.texture, 1);

                    drawTextInRectangle(std::to_string(d.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                for (enemyUpper e : x.enemyUpper)
                {
                    Sprite frame;

                    if (e.getBlocked())
                        frame = enemyUpperShoot[tick % 4];
                    else
                        frame = enemyUpperWalk[0];

                    float scale = 0.7;
                    float w = frame.width * scale;
                    float h = frame.height * scale;

                    float left = 150 + (e.getPosition() / 1000.0) * 585;
                    float top = 245 + i * 110 - h;

                    float health = e.getHealth() / 5.0;
                    float color = 0.3 + 0.7 * health;

                    drawRectangle(left + w, top, -w, h, 1, color, color, frame.texture, 1);
                    drawTextInRectangle(std::to_string(e.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                for (enemyLower e : x.enemyLower)
                {
                    Sprite frame;

                    if (e.getBlocked())
                        frame = enemyLowerShoot[tick % 2];
                    else
                        frame = enemyLowerWalk[0];

                    float scale = 0.7;
                    float w = frame.width * scale;
                    float h = frame.height * scale;

                    float left = 150 + (e.getPosition() / 1000.0) * 585;
                    float top = 245 + i * 110 - h;

                    float health = e.getHealth() / 5.0;
                    float color = 0.3 + 0.7 * health;

                    drawRectangle(left, top, w, h, 1, color, color, frame.texture, 1);
                    drawTextInRectangle(std::to_string(e.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                for (enemyMelee e : x.enemyMelee)
                {
                    Sprite frame;

                    if (e.getBlocked())
                        frame = enemyMeleeAttack[tick % 3];
                    else
                        frame = enemyMeleeWalk[tick % 2];

                    float scale = 0.7;
                    float w = frame.width * scale;
                    float h = frame.height * scale;

                    float left = 150 + (e.getPosition() / 1000.0) * 585;
                    float top = 245 + i * 110 - h;

                    float health = e.getHealth() / 5.0;
                    float color = 0.3 + 0.7 * health;

                    drawRectangle(left + w, top, -w, h, 1, color, color, frame.texture, 1);
                    drawTextInRectangle(std::to_string(e.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                for (Collectible c : x.collectibles)
                {
                    float width = 20;
                    float height = 16.6;
                    drawRectangle(150 + (c.getPosition() / 1000) * 585, (245 + i * 110) - height, width, height, 1, 1, 1, creditToken, 1);
                }
                for (Projectile p : x.projectiles)
                {
                    if (!p.isActive())
                    {
                        continue;
                    }
                    float width = 10;
                    float height = 4;
                    float y = 235 + i * 110;
                    if (p.getHeight())
                    {
                        y = 215 + i * 110;
                    }
                    drawRectangle(150 + (p.getPosition() / 1000) * 585, y, width, height, 1, 1, 1, 0, 1);
                }
            }
            leftClick = leftPressed;
        }

        if (game.getPhase() == 3)
        {
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);

            bool clicked = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            bool escpress = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;

            bool continueHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 230 && mouseY <= 275;
            bool restartHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 300 && mouseY <= 345;
            bool menuHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 370 && mouseY <= 415;

            // Draw pause screen
            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, pauseScreen, 1);
            drawRectangle(250, 150, 300, 290, 0, 0, 0, 0, 0.6f);
            drawTextInRectangle("Paused", 250, 165, 300, 50, 4, 1, 1, 1);

            auto button = [&](const char *label, float y, bool hovered)
            {
                drawRectangle(280, y, 240, 45, hovered ? 1 : 0.2f, hovered ? 0 : 0.6f, hovered ? 0 : 1, 0, 1);

                drawTextInRectangle(label, 280, y, 240, 45, 2, 0, 0, 0);
            };

            button("Continue", 230, continueHovered);
            button("Restart", 300, restartHovered);
            button("Main Menu", 370, menuHovered);

            // Handle button clicks
            if (clicked)
            {
                if (continueHovered)
                    game.resumeGame();

                else if (restartHovered)
                    game.restartGame();

                else if (menuHovered)
                    game.mainMenu();
            }
        }

        if (game.getPhase() == 4)
        { // victory (mazen)
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            bool mainMenuHovered = mouseX >= 50 && mouseX <= 350 && mouseY >= 500 && mouseY <= 560;
            bool restartHovered = mouseX >= 450 && mouseX <= 750 && mouseY >= 500 && mouseY <= 560;
            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, mainMenu);
            drawTextInRectangle("Victory!", 200, 150, 400, 80, 4, 0, 0, 0);
            if (mainMenuHovered)
            {
                drawRectangle(50, 500, 300, 60, 1, 0, 0, 0);
            }
            else
            {
                drawRectangle(50, 500, 300, 60, 0.2f, 0.6f, 1.0f, 0);
            }
            drawTextInRectangle("Main Menu", 50, 500, 300, 60, 2, 0, 0, 0);
            if (restartHovered)
            {
                drawRectangle(450, 500, 300, 60, 1, 0, 0, 0);
            }
            else
            {
                drawRectangle(450, 500, 300, 60, 0.2f, 0.6f, 1.0f, 0);
            }
            drawTextInRectangle("Restart", 450, 500, 300, 60, 2, 0, 0, 0);

            if (mainMenuHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
            {
                game.mainMenu();
            }
            if (restartHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
            {
                game.restartGame();
            }
        }
        if (game.getPhase() == 5)
        { // defeat (karam)
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            bool mainMenuHovered = mouseX >= 50 && mouseX <= 350 && mouseY >= 500 && mouseY <= 560;
            bool restartHovered = mouseX >= 450 && mouseX <= 750 && mouseY >= 500 && mouseY <= 560;
            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, mainMenu);
            drawTextInRectangle("Defeat", 200, 150, 400, 80, 4, 0, 0, 0);

            if (mainMenuHovered)
            {
                drawRectangle(50, 500, 300, 60, 1, 0, 0, 0);
            }
            else
            {
                drawRectangle(50, 500, 300, 60, 0.2f, 0.6f, 1.0f, 0);
            }
            drawTextInRectangle("Main Menu", 50, 500, 300, 60, 2, 0, 0, 0);
            if (restartHovered)
            {
                drawRectangle(450, 500, 300, 60, 1, 0, 0, 0);
            }
            else
            {
                drawRectangle(450, 500, 300, 60, 0.2f, 0.6f, 1.0f, 0);
            }
            drawTextInRectangle("Restart", 450, 500, 300, 60, 2, 0, 0, 0);

            if (mainMenuHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
            {
                game.mainMenu();
            }
            if (restartHovered && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
            {
                game.restartGame();
            }
        }
        /*STOP*/

        glfwSwapBuffers(window);
    }

    GLuint environmentTextures[] = {arcReactor, avengersBanner, ultronDecoration, captainShield, mjolnir, ironManHelmet, tesseract};
    glDeleteTextures(7, environmentTextures);
    glDeleteTextures(1, &creditToken);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
