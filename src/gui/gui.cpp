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
#include "miniaudio.h"

int g_screenWidth = 800;
int g_screenHeight = 600;
const float FRAME_TIME = 0.05;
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
    glPixelStorei(GL_UNPACK_ROW_LENGTH, width);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, sourceHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels + sourceY * width * 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    stbi_image_free(pixels);
    return texture;
}

struct Sprite
{
    GLuint texture = 0;
    float width = 0;
    float height = 0;
};
Sprite loadSprite(const std::string &path)
{
    int w, h, channels;
    stbi_info(path.c_str(), &w, &h, &channels);
    Sprite sprite;
    sprite.texture = loadTexture(path.c_str());
    sprite.width = (float)w;
    sprite.height = (float)h;
    return sprite;
}

void setupRectangle()
{
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    rectangleProgram = glCreateProgram();
    glAttachShader(rectangleProgram, vertexShader);
    glAttachShader(rectangleProgram, fragmentShader);
    glLinkProgram(rectangleProgram);
    float vertex[] = {
        0, 0, 0, 1, 1, 1,
        0, 1, 0, 1, 1, 1,
        1, 1, 0, 1, 1, 1,
        0, 0, 0, 1, 1, 1,
        1, 1, 0, 1, 1, 1,
        1, 0, 0, 1, 1, 1,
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
    glUseProgram(rectangleProgram);
    glUniform1i(glGetUniformLocation(rectangleProgram, "u_UseTexture"), texture != 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(rectangleProgram, "u_Texture"), 0);
    GLint transformLocation = glGetUniformLocation(rectangleProgram, "u_Transform");
    GLint tintLocation = glGetUniformLocation(rectangleProgram, "u_Tint");
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, transform);
    glUniform4f(tintLocation, red, green, blue, alpha);
    glBindVertexArray(rectangleVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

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

        drawRectangle(x + topLeft.x * scale, y + topLeft.y * scale, (bottomRight.x - topLeft.x) * scale, (bottomRight.y - topLeft.y) * scale, red, green, blue, 0, 1);
    }
}

void drawTextInRectangle(std::string text, float x, float y, float width, float height, float scale, float red, float green, float blue)
{
    float textWidth = stb_easy_font_width(text.data()) * scale;

    float textHeight = stb_easy_font_height(text.data()) * scale;

    drawText(text, x + (width - textWidth) / 2, y + (height - textHeight) / 2, scale, red, green, blue);
}

float progress(float t, float start, float end){
    float x = (t - start)/(end - start);
    if (x<0){
        return 0;
    }else if (x>1){
        return 1;
    }
    else{
        return x;
    }
    
}

float lerp(float a, float b, float p){
    return a + (b-a)*p;
}

float ease (float p){
    return p*p*(3- 2 * p);
}

void drawSprite(Sprite sprite,float x, float groundY, float scale, bool flip, float r, float g, float b, float alpha){
    float w = sprite.width * scale;
    float h = sprite.height * scale;
    float top= groundY - h;
    if (flip==false){
        drawRectangle(x, top, w, h, r, g, b, sprite.texture,alpha);
    }
    else {
        drawRectangle(x + w, top, -w, h, r, g, b, sprite.texture,alpha);
    }

}
void drawBubble(std::string text,float centerX,float y, float p){
    float w = 290 * p;
    float h= 34 * p;
    float left = centerX - w/2 ;
    drawRectangle(left,y,w,h,1,1,1,0,1);
    drawRectangle(centerX - 6, y + h -6,12,12,1,1,1,0,1,45);
    if(p==1){
        drawTextInRectangle(text, left,y,w,h,1.5,0,0,0);
    }
}
void drawSubtitle(std::string text){
    drawRectangle(0,560, g_screenWidth,40,0,0,0,0,0.6);
    drawTextInRectangle(text, 0,560,g_screenWidth,40,2,1,1,1);
}
struct Sound
{
    ma_sound sound;
    bool ready = false;
};

void loadSound(ma_engine& audio, Sound& sound, const char* path, bool loop = false)
{
    sound.ready = ma_sound_init_from_file(&audio, path, 0, nullptr, nullptr, &sound.sound) == MA_SUCCESS;
    if (sound.ready)
    {
        ma_sound_set_looping(&sound.sound, loop);
    }
    else
    {
        std::cerr << "Could not load sound: " << path << '\n';
    }
}

void playSound(Sound& sound)
{
    if (sound.ready)
    {
        ma_sound_stop(&sound.sound);
        ma_sound_seek_to_pcm_frame(&sound.sound, 0);
        ma_sound_start(&sound.sound);
    }
}

void setAudioVolume(ma_engine& audio, float volume)
{
    ma_engine_set_volume(&audio, volume);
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

    GLFWwindow *window = glfwCreateWindow(g_screenWidth, g_screenHeight, "Avengers Frontline", nullptr, nullptr);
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
    GLuint arcReactor = loadTexture("src/gui/assets/environment/arc_reactor_cutout.png");
    GLuint avengersBanner = loadTexture("src/gui/assets/environment/avengers_banner_source.jpg", 216, 170);
    GLuint ultronDecoration = loadTexture("src/gui/assets/environment/ultron_cutout.png");
    GLuint captainShield = loadTexture("src/gui/assets/environment/captain_shield_cutout.png");
    GLuint mjolnir = loadTexture("src/gui/assets/environment/mjolnir_cutout.png");
    GLuint ironManHelmet = loadTexture("src/gui/assets/environment/iron_man_helmet_cutout.png");
    GLuint tesseract = loadTexture("src/gui/assets/environment/tesseract_cutout.png");
    GLuint pauseScreen = loadTexture("src/gui/assets/pauseScreen.png");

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

    const std::string rangeDir = "src/gui/assets/characters/iron_man/";
    Sprite rangeIdle = loadSprite(rangeDir + "idle_1.png");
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

    const std::string projectileDir = "src/gui/assets/characters/projectiles/";
    Sprite projectileEnemy[2] = {loadSprite(projectileDir + "enemyProjectile_1.png") , loadSprite(projectileDir + "enemyProjectile_2.png")};
    Sprite projectileHero[2] = {loadSprite(projectileDir + "heroProjectile_1.png") , loadSprite(projectileDir + "heroProjectile_2.png")};
    Sprite meleeIdle = loadSprite(meleeDir + "idle_1.png");
    Sprite meleeHurt = loadSprite(meleeDir + "hurt_1.png");
    Sprite meleeShield = loadSprite(meleeDir + "shield_1.png");
    Sprite enemyMeleeIdle = loadSprite(enemyMeleeDir + "idle_1.png");
    Sprite enemyMeleeGauntlet = loadSprite(enemyMeleeDir + "gauntlet_1.png");
    Sprite enemyMeleeHurt = loadSprite(enemyMeleeDir + "hurt_1.png");

    ma_engine audio;
    Sound music;
    Sound collectibleSound;
    Sound laneSound;
    Sound placementSound;
    Sound winSound;
    Sound loseSound;
    int volumeLevel = 10;
    float volume = volumeLevel / 10.0f;
    bool musicPlaying = false;
    bool audioReady = ma_engine_init(nullptr, &audio) == MA_SUCCESS;

    if (audioReady)
    {
        setAudioVolume(audio, volume);
        loadSound(audio, music, "src/gui/assets/audio/backgroundMusic.mp3", true);
        loadSound(audio, collectibleSound, "src/gui/assets/audio/collectibleSound.mp3");
        loadSound(audio, laneSound, "src/gui/assets/audio/laneSelection.mp3");
        loadSound(audio, placementSound, "src/gui/assets/audio/playerPlacement.mp3");
        loadSound(audio, winSound, "src/gui/assets/audio/victorySound.mp3");
        loadSound(audio, loseSound, "src/gui/assets/audio/defeatSoundEffect.mp3");
    }
    else
    {
        std::cerr << "Could not start audio\n";
    }

    Game game;
    double prev = glfwGetTime();
    double curr = -1;
    double delta = -1;
    bool escapeButton = false;
    bool upButton = false;
    bool downButton = false;
    bool leftClick = false;
    bool placingDefense = false;
    bool optionsOpen = false;
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        bool leftPressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        bool rightPressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
        bool clicked = leftPressed && !leftClick;
        leftClick = leftPressed;
        curr = glfwGetTime();
        delta = curr - prev;
        prev = curr;
        if (audioReady)
        {
            setAudioVolume(audio, volume);
        }
        int previousMoney = game.getMoney();
        int previousPhase = game.getPhase();
        game.update(delta);
        if (game.getMoney() > previousMoney)
        {
            playSound(collectibleSound);
        }
        if (game.getPhase() != previousPhase)
        {
            if (game.getPhase() == 4)
            {
                playSound(winSound);
            }
            else if (game.getPhase() == 5)
            {
                playSound(loseSound);
            }
        }
        if (game.getPhase() != 2 || rightPressed)
        {
            placingDefense = false;
        }
        glClearColor(0.08, 0.10, 0.15, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        if (game.getPhase() == 0 && !optionsOpen)
        {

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

            if (exitHovered && clicked)
            {
                glfwSetWindowShouldClose(window, true);
            }

            if (startHovered && clicked)
            {
                game.startGame();
            }
            if (optionsHovered && clicked)
            {
                optionsOpen = true;
            }
        }
        else if (game.getPhase() == 0)
        {
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            bool minusHovered = mouseX >= 280 && mouseX <= 340 && mouseY >= 300 && mouseY <= 360;
            bool plusHovered = mouseX >= 460 && mouseX <= 520 && mouseY >= 300 && mouseY <= 360;
            bool backHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 400 && mouseY <= 445;

            if (clicked)
            {
                if (minusHovered && volumeLevel > 1)
                {
                    volumeLevel--;
                }
                else if (plusHovered && volumeLevel < 10)
                {
                    volumeLevel++;
                }
                else if (backHovered)
                {
                    optionsOpen = false;
                }
            }
            volume = volumeLevel / 10.0f;
            if (audioReady)
            {
                setAudioVolume(audio, volume);
            }

            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, mainMenu, 1);
            if (minusHovered)
            {
                drawRectangle(280, 300, 60, 60, 1, 0, 0, 0, 1);
            }
            else
            {
                drawRectangle(280, 300, 60, 60, 0.2, 0.6, 1, 0, 1);
            }
            drawTextInRectangle("-", 280, 300, 60, 60, 4, 0, 0, 0);
            drawTextInRectangle(std::to_string(volumeLevel), 360, 300, 80, 60, 4, 0, 0, 0);
            if (plusHovered)
            {
                drawRectangle(460, 300, 60, 60, 1, 0, 0, 0, 1);
            }
            else
            {
                drawRectangle(460, 300, 60, 60, 0.2, 0.6, 1, 0, 1);
            }
            drawTextInRectangle("+", 460, 300, 60, 60, 4, 0, 0, 0);
            if (backHovered)
            {
                drawRectangle(280, 400, 240, 45, 1, 0, 0, 0, 1);
            }
            else
            {
                drawRectangle(280, 400, 240, 45, 0.2, 0.6, 1, 0, 1);
            }
            drawTextInRectangle("Back", 280, 400, 240, 45, 2, 0, 0, 0);
        }

        if (game.getPhase() == 1)
        { // intro (azar)
            float t= game.getCutsceneTime();
            float groundY= 560;
            float scale =1.4;
            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, mainMenu, 1.0);
            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, pauseScreen, progress(t,2,5));
            drawRectangle(110, 400, 60, 54, 1, 1, 1, tesseract, 0.75 + 0.25 * std::sin(t * 4));
            float ironX=lerp(-70,110,ease(progress(t,2.3,5.3)));
            float ironLift= 80 * ease(progress(t,11.6,12)) - 80 * ease(progress(t,12.5,12.9));
            int ironFrame = int(t/0.15f) % 4;
            if (t<5.3){
                drawSprite(rangeWalk[ironFrame],ironX , groundY - ironLift, scale , false ,1,1,1,1);
            }
            else if (t>= 12 && t<12.5){
                drawSprite(rangeAttack[int((t-12)/0.125f)%4],ironX , groundY - ironLift, scale , false ,1,1,1,1);
            }
            else if (t>= 11.6 && t<12.9){
                drawSprite(rangeJump,ironX , groundY - ironLift, scale , false ,1,1,1,1);
            }
            else{
                drawSprite(rangeIdle,ironX , groundY - ironLift, scale , false ,1,1,1,1);
            }
            float capX=lerp(-70,200,ease(progress(t,2,5)));
            int capFrame = int(t/0.15f) % 4;
            float capLift= 70 * std::sin(progress(t,11.5,12)*3.14159f);
            if (t<5){
                drawSprite(meleeWalk[capFrame],capX , groundY - capLift, scale , false ,1,1,1,1);
            }
            else if (t>=10.2 && t<10.8){
                drawSprite(meleeDuck,capX,groundY - capLift,scale,false,1,1,1,1);
            }
            else if(t>=11.5 && t<12){
                drawSprite(meleeJump,capX,groundY - capLift, scale,false,1,1,1,1);
            }
            else if (t>=12.5 && t<12.8){
                drawSprite(meleeAttack[int((t-12.5)/0.1f)% 3], capX,groundY-capLift,scale,false,1,1,1,1) ;
            }
            else{
                drawSprite(meleeIdle,capX , groundY - capLift, scale , false ,1,1,1,1);
            }
            float doomX=lerp(900,620,ease(progress(t,3,5.5)))+ 300* ease(progress(t,13.5,15));
            float doomY = groundY + 3 * std::sin(t*10);
            if (t>=11 && t<11.4){
                drawSprite(enemyLowerShoot[int((t-11)/0.2f) % 2], doomX,doomY,scale, false,1,1,1,1);
            }
            else{
                 drawSprite(enemyLowerWalk[0],doomX,doomY,scale,false,1,1,1,1);
            }
            if (t>=8.5){
                float magX= lerp(850,690,ease(progress(t,8.5,10))) + 200 * ease(progress(t,13.5,14.8));
                float magY = groundY - 80 + 4* std::sin(t*6) - 150 * ease(progress(t,13.5,14.8));
                float magTint =1;
                if (t>=12.4 && t<12.7){
                    magTint=0.3;
                }
                if (t>= 10 && t<10.6){
                    drawSprite(enemyUpperShoot[int((t-10)/0.15f)%4],magX,magY,scale,true,1,magTint,magTint,1);
                }
                else{
                    drawSprite(enemyUpperWalk[0], magX,magY,scale,true,1,magTint,magTint,1);
                }
            }
            float thanosX = lerp(850, 450, ease(progress(t,2.5,5)))+ 400 * ease(progress(t,13.5,15));
            float thanosPush = 20 * std::sin(progress(t,12.9,13.3) * 3.14159f);
            int thanosFrame = int(t/0.2f) % 2;
            if (t<5){
                drawSprite(enemyMeleeWalk[thanosFrame],thanosX +thanosPush, groundY, scale , true ,1,1,1,1);
            }
            else if (t<6.5){
                drawSprite(enemyMeleeGauntlet,thanosX +thanosPush, groundY, scale , true ,1,1,1,1);
            }
            else if (t>=12.9 && t<13.3){
                drawSprite(enemyMeleeHurt,thanosX +thanosPush,groundY , scale, true,1,0.3,0.3,1);
            }
            else if (t>=13.5){
                drawSprite(enemyMeleeWalk[thanosFrame],thanosX + thanosPush , groundY, scale , true ,1,1,1,1);
            }
            else {
                drawSprite(enemyMeleeIdle,thanosX + thanosPush , groundY, scale , true ,1,1,1,1);
            }
            if (t>=11.2 && t<11.8){
                float lowX =lerp(590, 190 , progress (t,11.2,11.8));
                drawRectangle(lowX,490,50,48,1,1,1,projectileEnemy[int(t/0.1f)%2].texture,1-progress(t,11.6,11.8));
            }
            if (t>=10 && t<10.7){
                float shotX = lerp(660,190,progress(t,10,10.7));
                float shotY = lerp(365,440,progress(t,10,10.7));
                drawRectangle(shotX, shotY ,50 ,48 ,1,1,1,projectileEnemy[int(t/0.1f) % 2].texture,1 - progress(t,10.5,10.7));
            }
            if (t>= 12 && t<12.5){
            float blastX= lerp(190,680,progress(t,12,12.5));
            float blastY= 375;
            drawRectangle(blastX,blastY,50,43,1,1,1,projectileHero[int(t/0.1f)%2].texture,1);
           }
            if (t>=12.5 && t<13.5){
                float shieldX =280 +180 *progress(t,12.5,13) -180 * progress(t,13,13.5);
                drawRectangle(shieldX ,458,40,40,1,1,1,meleeShield.texture,1,t*720);
            }
            drawRectangle(0, 0, g_screenWidth, g_screenHeight, 1, 1, 1, battleArena, progress(t ,14,15));
            if ( t>= 5 && t<6.5){
                drawBubble("Hand over the Tesseract",thanosX + 45,360,progress(t,5,5.2));
            }
            else if (t>=6.5 && t<8){
                drawBubble("You'll have to get through us", capX + 35,390,progress(t,6.5,6.7));
            }
            else if (t>=8 && t <9.5){
                drawBubble("Then I'll take it by force!",thanosX + 45 , 380, progress(t,8,8.2));
            }
            if (t<3){
                drawSubtitle("The Tesseract is kept safe at Avengers HQ.");
            }
            else if (t>=3 && t<5){
                drawSubtitle("But Thanos has come to take its power...");
            }
            else if(t>=13.5){
                drawSubtitle("Defend the base!");
            }
            drawRectangle(0,0,g_screenWidth,g_screenHeight,0,0,0,0,1-progress(t,0,1));
            
        }

        if (game.getPhase() == 2)
        {
            bool escapePressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
            bool upPressed = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
            bool downPressed = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
            if (escapePressed && !escapeButton)
            {
                game.pauseGame();
                placingDefense = false;
            }
            escapeButton = escapePressed;
            bool gameplayClick = clicked && !rightPressed && game.getPhase() == 2;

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
            drawRectangle(0, 190, 130, 74, 1, 1, 1, arcReactor, 1);
            drawRectangle(160, 113, 210, 59.5, 1, 1, 1, avengersBanner, 1);
            drawRectangle(710, 470, 52, 79.2, 1, 1, 1, ultronDecoration, 1, 65);
            drawRectangle(350, 485, 52, 34, 1, 1, 1, captainShield, 1, -12);
            drawRectangle(490, 540, 78, 40.6, 1, 1, 1, mjolnir, 1, -8);
            drawRectangle(215, 531, 34, 54.8, 1, 1, 1, ironManHelmet, 1, -10);
            drawRectangle(642, 529, 45, 40.2, 1, 1, 1, tesseract, 1);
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

            if (gameplayClick)
            {
                if (meleeHovered)
                {
                    placingDefense = false;
                    if (game.placePlayer(0))
                    {
                        playSound(placementSound);
                    }
                }
                else if (rangeHovered)
                {
                    placingDefense = false;
                    if (game.placePlayer(1))
                    {
                        playSound(placementSound);
                    }
                }
                else if (defenseHovered)
                {
                    if (placingDefense)
                    {
                        placingDefense = false;
                    }
                    else if (game.isUnlocked(2))
                    {
                        placingDefense = true;
                    }
                }
            }

            if (game.isUnlocked(0))
            {
                if (meleeHovered)
                {
                    drawRectangle(15, 15, 90, 100, 0, 1, 0, 0, 1);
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
            drawTextInRectangle("Melee", 20, 20, 80, 50, 1.5, 0, 0, 0);
            drawRectangle(30, 82, 18, 15, 1, 1, 1, creditToken, 1);
            drawTextInRectangle(std::to_string(game.getPrice(0)), 52, 76, 35, 27, 1.5, 0, 0, 0);

            if (game.isUnlocked(1))
            {
                if (rangeHovered)
                {
                    drawRectangle(105, 15, 90, 100, 1, 0, 0, 0, 1);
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
            drawTextInRectangle("Ranged", 110, 20, 80, 50, 1.5, 0, 0, 0);
            drawRectangle(120, 82, 18, 15, 1, 1, 1, creditToken, 1);
            drawTextInRectangle(std::to_string(game.getPrice(1)), 142, 76, 35, 27, 1.5, 0, 0, 0);

            if (placingDefense || game.isUnlocked(2))
            {
                if (defenseHovered || placingDefense)
                {
                    drawRectangle(195, 15, 90, 100, 0, 0, 1, 0, 1);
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
            drawTextInRectangle("Defense", 200, 20, 80, 50, 1.5, 0, 0, 0);
            drawRectangle(210, 82, 18, 15, 1, 1, 1, creditToken, 1);
            drawTextInRectangle(std::to_string(game.getPrice(2)), 232, 76, 35, 27, 1.5, 0, 0, 0);

            int tick = int(game.getTime() / FRAME_TIME);
            for (int i = 0; i <= 2; i++)
            {
                float laneY = 175 + i * 110;
                bool laneHovered = (mouseX >= 150) && (mouseX <= 735) && (mouseY >= laneY) && (mouseY <= laneY + 100);
                if (laneHovered && gameplayClick)
                {
                    if (placingDefense)
                    {
                        float position = (mouseX - 150) * 1000 / 585;
                        if (game.placeDefense(i, position))
                        {
                            placingDefense = false;
                            playSound(placementSound);
                        }
                    }
                    else
                    {
                        game.selectLane(i);
                        playSound(laneSound);
                    }
                }
                Lane x = game.getLane(i);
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
                for (Melee m : x.melee)
                {
                    Sprite frame;

                    if (m.getJumping())
                        frame = meleeJump;
                    else if (m.getDucking())
                        frame = meleeDuck;
                    else if (m.getBlocked())
                        frame = meleeAttack[(tick % 16) * 3 / 16];
                    else
                        frame = meleeWalk[(tick / 3) % 4];

                    float w = 40;
                    float h = m.getDucking() ? 30 : 60;

                    float left = 150 + (m.getPosition() / 1000.0) * 585;
                    float top = 255 + i * 110 - h;

                    if (m.getJumping())
                        top -= 25;

                    float health = m.getHealth() / 5.0;
                    float color = 0.3 + 0.7 * health;

                    drawRectangle(left, top, w, h, 1, color, color, frame.texture, 1);

                    drawTextInRectangle(std::to_string(m.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                for (Range r : x.range)
                {
                    Sprite frame;

                    if (r.getJumping())
                        frame = rangeJump;
                    else if (r.getDucking())
                        frame = rangeDuck;
                    else if (tick % 32 >= 24)
                        frame = rangeAttack[(tick % 32 - 24) / 2];
                    else if (r.getBlocked())
                        frame = rangeIdle;
                    else
                        frame = rangeWalk[(tick / 3) % 4];

                    float w = 40;
                    float h = r.getDucking() ? 30 : 60;

                    float left = 150 + (r.getPosition() / 1000.0) * 585;
                    float top = 255 + i * 110 - h;

                    if (r.getJumping())
                        top -= 25;

                    float health = r.getHealth() / 5.0;
                    float color = 0.3 + 0.7 * health;

                    drawRectangle(left, top, w, h, 1, color, color, frame.texture, 1);

                    drawTextInRectangle(std::to_string(r.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }

                for (Defense d : x.defense)
                {
                    bool underAttack = false;

                    for (enemyUpper e : x.enemyUpper)
                        if (std::abs(e.getPosition() - d.getPosition()) <= 44.01)
                            underAttack = true;

                    for (enemyLower e : x.enemyLower)
                        if (std::abs(e.getPosition() - d.getPosition()) <= 44.01)
                            underAttack = true;

                    for (enemyMelee e : x.enemyMelee)
                        if (std::abs(e.getPosition() - d.getPosition()) <= 44.01)
                            underAttack = true;

                    Sprite frame = defenseIdle;

                    if (underAttack && (tick / 10) % 2 == 0)
                        frame = defenseAttack;

                    float w = 40;
                    float h = 60;

                    float left = 150 + (d.getPosition() / 1000.0) * 585;
                    float top = 255 + i * 110 - h;

                    float health = d.getHealth() / 7.0;
                    float color = 0.3 + 0.7 * health;

                    drawRectangle(left, top, w, h, 1, color, color, frame.texture, 1);

                    drawTextInRectangle(std::to_string(d.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                for (enemyUpper e : x.enemyUpper)
                {
                    Sprite frame;
                    frame = enemyUpperShoot[(tick / 20) % 4];

                    float w = 40;
                    float h = 60;

                    float left = 150 + (e.getPosition() / 1000.0) * 585;
                    float top = 255 + i * 110 - h;

                    float health = e.getHealth() / 5.0;
                    float color = 0.3 + 0.7 * health;

                    drawRectangle(left + w, top, -w, h, 1, color, color, frame.texture, 1);
                    drawTextInRectangle(std::to_string(e.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                for (enemyLower e : x.enemyLower)
                {
                    Sprite frame;

                    frame = enemyLowerShoot[(tick / 40) % 2];

                    float w = 40;
                    float h = 60;

                    float left = 150 + (e.getPosition() / 1000.0) * 585;
                    float top = 255 + i * 110 - h;

                    float health = e.getHealth() / 5.0;
                    float color = 0.3 + 0.7 * health;

                    drawRectangle(left, top, w, h, 1, color, color, frame.texture, 1);
                    drawTextInRectangle(std::to_string(e.getHealth()), left, top - 18, w, 16, 1, 1, 1, 1);
                }
                for (enemyMelee e : x.enemyMelee)
                {
                    Sprite frame;

                    if (e.getBlocked())
                        frame = enemyMeleeAttack[(tick % 20) * 3 / 20];
                    else
                        frame = enemyMeleeWalk[(tick / 3) % 2];

                    float w = 40;
                    float h = 60;

                    float left = 150 + (e.getPosition() / 1000.0) * 585;
                    float top = 255 + i * 110 - h;

                    float health = e.getHealth() / 7.0;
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
                    Sprite frame;

                    if (p.getVelocity() > 0)
                    {
                        frame = projectileHero[(tick / 8) % 2];
                    }
                    if (p.getVelocity() < 0)
                    {
                        frame = projectileEnemy[(tick / 8) % 2];
                    }
                    if (!p.isActive())
                    {
                        continue;
                    }
                    float width = 35;
                    float height = 15;
                    float y = 220 + i * 110 - height / 2;
                    if (p.getVelocity() < 0)
                    {
                        y = (p.getHeight() ? 210 : 240) + i * 110 - height / 2;
                    }
                    drawRectangle(150 + (p.getPosition() / 1000) * 585, y, width, height, 1, 1, 1, frame.texture, 1);
                }
            }
        }

        if (game.getPhase() == 3)
        {
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);

            bool escpress = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;

            bool continueHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 230 && mouseY <= 275;
            bool restartHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 300 && mouseY <= 345;
            bool menuHovered = mouseX >= 280 && mouseX <= 520 && mouseY >= 370 && mouseY <= 415;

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
        {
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
                drawRectangle(50, 500, 300, 60, 0.2, 0.6, 1.0, 0);
            }
            drawTextInRectangle("Main Menu", 50, 500, 300, 60, 2, 0, 0, 0);
            if (restartHovered)
            {
                drawRectangle(450, 500, 300, 60, 1, 0, 0, 0);
            }
            else
            {
                drawRectangle(450, 500, 300, 60, 0.2, 0.6, 1.0, 0);
            }
            drawTextInRectangle("Restart", 450, 500, 300, 60, 2, 0, 0, 0);

            if (mainMenuHovered && clicked)
            {
                game.mainMenu();
            }
            if (restartHovered && clicked)
            {
                game.restartGame();
            }
        }
        if (game.getPhase() == 5)
        {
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
                drawRectangle(50, 500, 300, 60, 0.2, 0.6, 1.0, 0);
            }
            drawTextInRectangle("Main Menu", 50, 500, 300, 60, 2, 0, 0, 0);
            if (restartHovered)
            {
                drawRectangle(450, 500, 300, 60, 1, 0, 0, 0);
            }
            else
            {
                drawRectangle(450, 500, 300, 60, 0.2, 0.6, 1.0, 0);
            }
            drawTextInRectangle("Restart", 450, 500, 300, 60, 2, 0, 0, 0);

            if (mainMenuHovered && clicked)
            {
                game.mainMenu();
            }
            if (restartHovered && clicked)
            {
                game.restartGame();
            }
        }

        if (music.ready)
        {
            if (game.getPhase() == 2 && !musicPlaying)
            {
                if (ma_sound_start(&music.sound) == MA_SUCCESS)
                {
                    musicPlaying = true;
                }
            }
            else if (game.getPhase() != 2 && musicPlaying)
            {
                ma_sound_stop(&music.sound);
                musicPlaying = false;
            }
        }

        glfwSwapBuffers(window);
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
