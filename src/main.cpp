#include <glad.h>
#define GLFW_INCLUDE_NONE
#include <glfw3.h>
#include "game/game.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr float WIDTH = 1100;
constexpr float HEIGHT = 760;

struct Color { float r, g, b; };
struct Box { float x, y, w, h; };
struct Vertex { float x, y; Color color; };
constexpr Color INK{0.12f, 0.16f, 0.21f};
constexpr Color WHITE{1, 1, 1};
constexpr Color MUTED{0.40f, 0.45f, 0.51f};
constexpr Color BLUE{0.17f, 0.40f, 0.85f};
constexpr Color TEAL{0.05f, 0.55f, 0.51f};
constexpr Color GRAY{0.38f, 0.43f, 0.50f};
constexpr Color RED{0.83f, 0.23f, 0.26f};
constexpr Color ORANGE{0.88f, 0.40f, 0.12f};
constexpr Color PURPLE{0.58f, 0.28f, 0.69f};
constexpr Color GOLD{0.95f, 0.68f, 0.12f};

bool contains(Box box, float x, float y) {
    return x >= box.x && x <= box.x + box.w && y >= box.y && y <= box.y + box.h;
}

// Five-by-seven letters, drawn with the same rectangles as everything else.
const unsigned char FONT[36][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, // A B
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30}, // C D
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16}, // E F
    {14,17,16,23,17,17,14}, {17,17,17,31,17,17,17}, // G H
    {31,4,4,4,4,4,31}, {7,2,2,2,18,18,12},       // I J
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31}, // K L
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, // M N
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16}, // O P
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17}, // Q R
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},       // S T
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4}, // U V
    {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17}, // W X
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},       // Y Z
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},     // 0 1
    {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},       // 2 3
    {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},     // 4 5
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},     // 6 7
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}  // 8 9
};

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[2048]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(std::string("Shader compilation failed: ") + log);
    }
    return shader;
}

class Drawing {
    GLuint program = 0, vao = 0, buffer = 0;
    std::vector<Vertex> vertices;

public:
    Drawing() {
        const char* vertexSource = R"(
            #version 410 core
            layout(location = 0) in vec2 position;
            layout(location = 1) in vec3 color;
            out vec3 vertexColor;
            void main() {
                gl_Position = vec4(position.x / 550.0 - 1.0,
                                   1.0 - position.y / 380.0, 0.0, 1.0);
                vertexColor = color;
            }
        )";
        const char* fragmentSource = R"(
            #version 410 core
            in vec3 vertexColor;
            out vec4 outputColor;
            void main() { outputColor = vec4(vertexColor, 1.0); }
        )";
        GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
        GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        GLint success = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success) {
            char log[2048]{};
            glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            glDeleteProgram(program);
            throw std::runtime_error(std::string("Shader linking failed: ") + log);
        }
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &buffer);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }

    ~Drawing() {
        glDeleteBuffers(1, &buffer);
        glDeleteVertexArrays(1, &vao);
        glDeleteProgram(program);
    }

    void rectangle(Box b, Color color) {
        vertices.insert(vertices.end(), {
            {b.x, b.y, color}, {b.x + b.w, b.y, color}, {b.x + b.w, b.y + b.h, color},
            {b.x, b.y, color}, {b.x + b.w, b.y + b.h, color}, {b.x, b.y + b.h, color}
        });
    }

    void outline(Box b, Color color, float thickness = 2) {
        rectangle({b.x, b.y, b.w, thickness}, color);
        rectangle({b.x, b.y + b.h - thickness, b.w, thickness}, color);
        rectangle({b.x, b.y, thickness, b.h}, color);
        rectangle({b.x + b.w - thickness, b.y, thickness, b.h}, color);
    }

    void text(float x, float y, const std::string& value, Color color = INK, float scale = 2) {
        for (unsigned char original : value) {
            char c = static_cast<char>(std::toupper(original));
            int index = c >= 'A' && c <= 'Z' ? c - 'A' :
                        c >= '0' && c <= '9' ? c - '0' + 26 : -1;
            for (int row = 0; row < 7; row++) {
                unsigned char bits = index >= 0 ? FONT[index][row] : 0;
                if (c == ':' && (row == 2 || row == 5)) bits = 4;
                if (c == '-' && row == 3) bits = 14;
                if (c == '/' && row < 5) bits = 1 << row;
                if (c == '.' && row == 6) bits = 4;
                for (int col = 0; col < 5; col++) {
                    if (bits & (1 << (4 - col)))
                        rectangle({x + col * scale, y + row * scale, scale, scale}, color);
                }
            }
            x += 6 * scale;
        }
    }

    void centered(float y, const std::string& value, Color color = INK, float scale = 2) {
        text((WIDTH - (value.size() * 6 - 1) * scale) / 2, y, value, color, scale);
    }

    void flush(GLFWwindow* window) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.12f, 0.16f, 0.21f, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        float scale = std::min(width / WIDTH, height / HEIGHT);
        int viewWidth = static_cast<int>(WIDTH * scale);
        int viewHeight = static_cast<int>(HEIGHT * scale);
        glViewport((width - viewWidth) / 2, (height - viewHeight) / 2, viewWidth, viewHeight);
        glUseProgram(program);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
        vertices.clear();
    }
};

enum class Action { Start, Skip, Pause, Restart, Menu, Melee, Range, Defense, Jump, Duck };
struct Button { Box box; Action action; bool enabled; };

class App {
    Drawing drawing;
    std::vector<Button> buttons;
    float mouseX = -1, mouseY = -1;
    std::string message;
    double messageUntil = 0;

    void notify(const std::string& value) {
        message = value;
        messageUntil = glfwGetTime() + 3;
    }

    void button(Box box, const std::string& label, Action action, bool enabled = true,
                Color color = INK) {
        Color background = enabled ? color : Color{0.80f, 0.82f, 0.85f};
        if (enabled && contains(box, mouseX, mouseY))
            background = {color.r * 0.8f, color.g * 0.8f, color.b * 0.8f};
        drawing.rectangle(box, background);
        drawing.text(box.x + (box.w - (label.size() * 6 - 1) * 2) / 2,
                     box.y + (box.h - 14) / 2, label, enabled ? WHITE : MUTED);
        buttons.push_back({box, action, enabled});
    }

    bool canPlace(int type) {
        int count = static_cast<int>(game.getSelectedLanes().size());
        return game.getPhase() == 2 && count > 0 && game.isUnlocked(type)
            && game.getMoney() >= count * game.getPrice(type);
    }

    float screenX(float position) { return 126 + position * 0.9f; }

    void unit(float position, float ground, int health, int maxHealth, Color color,
              const std::string& label, bool jumping = false, bool ducking = false,
              bool wall = false) {
        if (health <= 0) return;
        float w = wall ? 46.8f : 32.4f;
        float h = wall ? 64 : ducking ? 22 : 46;
        float x = screenX(position) - w / 2;
        float y = ground - h - (jumping ? 32 : 0);
        drawing.rectangle({x, y, w, h}, color);
        drawing.outline({x, y, w, h}, INK, 1);
        drawing.text(x + (w - 10) / 2, y + (h - 14) / 2, label, WHITE);
        drawing.rectangle({x, y - 9, w, 4}, Color{0.76f, 0.79f, 0.82f});
        drawing.rectangle({x, y - 9, w * std::clamp(health / float(maxHealth), 0.0f, 1.0f), 4}, TEAL);
    }

    void lane(int index) {
        float y = 152 + index * 136;
        float ground = y + 100;
        Lane& lane = game.getLane(index);
        auto selected = game.getSelectedLanes();
        bool active = std::find(selected.begin(), selected.end(), index) != selected.end();
        drawing.rectangle({24, y, 1052, 120}, active ? Color{0.88f, 0.94f, 1} : WHITE);
        drawing.outline({24, y, 1052, 120}, active ? BLUE : Color{0.81f, 0.84f, 0.87f});
        drawing.text(38, y + 16, "LANE", MUTED);
        drawing.text(50, y + 43, std::to_string(index + 1), active ? BLUE : INK, 3);
        drawing.rectangle({103, y + 10, 3, 100}, RED);
        drawing.rectangle({106, ground, 950, 2}, Color{0.78f, 0.82f, 0.85f});
        for (auto& item : lane.collectibles)
            drawing.rectangle({screenX(item.getPosition()) - 5, ground - 10, 10, 10}, GOLD);
        for (auto& p : lane.melee)
            unit(p.getPosition(), ground, p.getHealth(), 5, TEAL, "M", p.getJumping(), p.getDucking());
        for (auto& p : lane.range)
            unit(p.getPosition(), ground, p.getHealth(), 5, BLUE, "R", p.getJumping(), p.getDucking());
        for (auto& p : lane.defense)
            unit(p.getPosition(), ground, p.getHealth(), 7, GRAY, "D", false, false, true);
        for (auto& e : lane.enemyUpper)
            unit(e.getPosition(), ground, e.getHealth(), 5, RED, "U");
        for (auto& e : lane.enemyLower)
            unit(e.getPosition(), ground, e.getHealth(), 5, ORANGE, "L");
        for (auto& e : lane.enemyMelee)
            unit(e.getPosition(), ground, e.getHealth(), 7, PURPLE, "H");
        for (auto& shot : lane.projectiles) {
            if (!shot.isActive()) continue;
            float height = shot.getHeight() ? 36 : 13;
            drawing.rectangle({screenX(shot.getPosition()) - 5, ground - height - 2, 10, 5},
                              shot.getVelocity() > 0 ? BLUE : shot.getHeight() ? RED : ORANGE);
        }
    }

    void overlay() {
        int phase = game.getPhase();
        if (phase == 2) return;
        // A modal panel: clicks cannot reach the battlefield beneath it.
        buttons.clear();
        drawing.rectangle({206, 193, 688, 330}, WHITE);
        drawing.outline({206, 193, 688, 330}, INK, 3);
        if (phase == 0) {
            drawing.centered(222, "BOX BATTLE", INK, 4);
            drawing.centered(280, "THREE LANES. THREE WAVES. JUST BOXES.");
            drawing.centered(320, "SELECT LANES AND DEPLOY YOUR UNITS.", MUTED);
            drawing.centered(352, "STOP ENEMIES REACHING THE LEFT EDGE.", MUTED);
            button({400, 409, 300, 52}, "START / ENTER", Action::Start);
        } else if (phase == 1) {
            drawing.centered(225, "GET READY", INK, 4);
            drawing.centered(283, "M MELEE    R RANGED    D DEFENSE");
            drawing.centered(319, "SPACE JUMPS OVER LOW ORANGE SHOTS.", MUTED);
            drawing.centered(351, "DOWN DUCKS UNDER HIGH RED SHOTS.", MUTED);
            int seconds = static_cast<int>(std::ceil(15 - game.getCutsceneTime()));
            drawing.centered(389, "STARTING IN " + std::to_string(seconds));
            button({400, 437, 300, 50}, "SKIP / ENTER", Action::Skip);
        } else {
            std::string title = phase == 3 ? "PAUSED" : phase == 4 ? "YOU WIN" : "LANE BREACHED";
            drawing.centered(232, title, phase == 5 ? RED : INK, 4);
            drawing.centered(300, phase == 3 ? "TAKE YOUR TIME." :
                             phase == 4 ? "ALL THREE WAVES CLEARED." : "AN ENEMY REACHED YOUR SIDE.", MUTED);
            button({400, 355, 300, 50}, phase == 3 ? "RESUME / ENTER" : "PLAY AGAIN / ENTER",
                   phase == 3 ? Action::Pause : Action::Restart);
            button({400, 423, 300, 50}, "MAIN MENU", Action::Menu, true, GRAY);
        }
    }

public:
    Game game;

    void cursor(GLFWwindow* window, double x, double y) {
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        float scale = std::min(width / WIDTH, height / HEIGHT);
        if (scale <= 0) return;
        mouseX = (float(x) - (width - WIDTH * scale) / 2) / scale;
        mouseY = (float(y) - (height - HEIGHT * scale) / 2) / scale;
    }

    void click() {
        for (const auto& b : buttons) {
            if (contains(b.box, mouseX, mouseY)) {
                if (b.enabled) perform(b.action);
                return;
            }
        }
        if (game.getPhase() != 2) return;
        for (int i = 0; i < 3; i++)
            if (contains({24, 152.0f + i * 136, 1052, 120}, mouseX, mouseY)) game.selectLane(i);
    }

    void perform(Action action) {
        if (action == Action::Start || action == Action::Restart) {
            game.startGame();
            message.clear();
        } else if (action == Action::Skip) {
            while (game.getPhase() == 1) game.update(0.25f);
        } else if (action == Action::Menu) {
            game.mainMenu();
            message.clear();
        } else if (action == Action::Pause) {
            if (game.getPhase() == 3) game.resumeGame();
            else game.pauseGame();
        } else if (game.getPhase() == 2) {
            auto selected = game.getSelectedLanes();
            if (selected.empty()) { notify("SELECT A LANE FIRST."); return; }
            if (action == Action::Jump || action == Action::Duck) {
                for (int index : selected) {
                    if (action == Action::Jump) game.getLane(index).jumpPlayers();
                    else game.getLane(index).duckPlayers();
                }
            } else {
                int type = action == Action::Melee ? 0 : action == Action::Range ? 1 : 2;
                if (!game.isUnlocked(type)) {
                    notify("NEED " + std::to_string(type == 0 ? 10 : type == 1 ? 40 : 60) + " CREDITS TO UNLOCK.");
                } else if (!game.placePlayer(type)) notify("NOT ENOUGH CREDITS FOR ALL SELECTED LANES.");
                else notify("UNITS DEPLOYED.");
            }
        }
    }

    void key(int key) {
        int phase = game.getPhase();
        if (key == GLFW_KEY_ENTER) {
            perform(phase == 0 ? Action::Start : phase == 1 ? Action::Skip :
                    phase == 3 ? Action::Pause : phase >= 4 ? Action::Restart : Action::Skip);
        } else if (key == GLFW_KEY_P || key == GLFW_KEY_ESCAPE) {
            perform(Action::Pause);
        } else if (phase == 2) {
            if (key >= GLFW_KEY_1 && key <= GLFW_KEY_3) game.selectLane(key - GLFW_KEY_1);
            if (key == GLFW_KEY_M) perform(Action::Melee);
            if (key == GLFW_KEY_R) perform(Action::Range);
            if (key == GLFW_KEY_D) perform(Action::Defense);
            if (key == GLFW_KEY_SPACE || key == GLFW_KEY_UP) perform(Action::Jump);
            if (key == GLFW_KEY_DOWN) perform(Action::Duck);
        }
    }

    void render(GLFWwindow* window) {
        buttons.clear();
        drawing.rectangle({0, 0, WIDTH, HEIGHT}, Color{0.94f, 0.95f, 0.97f});
        drawing.text(24, 25, "BOX BATTLE", INK, 4);
        drawing.text(24, 76, "CREDITS " + std::to_string(game.getMoney()) +
                     "    WAVE " + std::to_string(game.getWave()) + "/3    ENEMIES " +
                     std::to_string(game.getEnemyCount()));
        bool playing = game.getPhase() == 2;
        button({700, 25, 112, 42}, "PAUSE", Action::Pause, playing);
        button({824, 25, 112, 42}, "RESTART", Action::Restart, playing);
        button({948, 25, 128, 42}, "MENU", Action::Menu, playing);
        drawing.text(24, 120, "SELECTED LANES: " + std::to_string(game.getSelectedLanes().size()), BLUE);
        drawing.text(548, 120, "CLICK A LANE OR PRESS 1 / 2 / 3", MUTED);
        for (int i = 0; i < 3; i++) lane(i);
        button({24, 570, 195, 48}, "M: MELEE 10", Action::Melee, canPlace(0), TEAL);
        button({231, 570, 195, 48}, "R: RANGE 20", Action::Range, canPlace(1), BLUE);
        button({438, 570, 195, 48}, "D: WALL 30", Action::Defense, canPlace(2), GRAY);
        bool selected = playing && !game.getSelectedLanes().empty();
        button({650, 570, 190, 48}, "SPACE: JUMP", Action::Jump, selected);
        button({852, 570, 224, 48}, "DOWN: DUCK", Action::Duck, selected);
        drawing.text(24, 637, glfwGetTime() < messageUntil ? message :
                     "RANGE UNLOCKS AT 40 CREDITS. DEFENSE UNLOCKS AT 60.", MUTED);
        const Color colors[] = {TEAL, BLUE, GRAY, RED, ORANGE, PURPLE};
        const char* names[] = {"MELEE", "RANGE", "DEFENSE", "HIGH SHOT", "LOW SHOT", "HARD MELEE"};
        for (int i = 0; i < 6; i++) {
            float x = 24 + i * 178;
            drawing.rectangle({x, 677, 12, 12}, colors[i]);
            drawing.text(x + 20, 678, names[i], MUTED, 1.5f);
        }
        drawing.text(24, 724, "GOLD BOXES GIVE CREDITS.    P PAUSES.    ENTER STARTS OR SKIPS.", MUTED, 1.5f);
        overlay();
        drawing.flush(window);
    }
};

// Optional render smoke check, including a frame capture for inspecting the GUI.
void saveFrame(GLFWwindow* window, const char* path) {
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    std::vector<unsigned char> pixels(width * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << width << " " << height << "\n255\n";
    for (int y = height - 1; y >= 0; y--)
        file.write(reinterpret_cast<const char*>(pixels.data() + y * width * 3), width * 3);
    if (!file) throw std::runtime_error("Could not save the frame capture.");
}

int run(GLFWwindow* window, bool smoke, const char* capture) {
    App app;
    glfwSetWindowUserPointer(window, &app);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (action == GLFW_PRESS) static_cast<App*>(glfwGetWindowUserPointer(w))->key(key);
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int button, int action, int) {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
            double x, y;
            glfwGetCursorPos(w, &x, &y);
            App* app = static_cast<App*>(glfwGetWindowUserPointer(w));
            app->cursor(w, x, y);
            app->click();
        }
    });
    if (smoke) {
        app.render(window); // Menu.
        app.key(GLFW_KEY_ENTER);
        app.render(window); // Introduction.
        app.key(GLFW_KEY_ENTER);
        app.key(GLFW_KEY_1);
        app.key(GLFW_KEY_M);
        if (app.game.getPhase() != 2 || app.game.getMoney() != 20 || app.game.getLane(0).melee.size() != 1)
            throw std::runtime_error("Start, lane selection, or deployment failed.");
        app.key(GLFW_KEY_SPACE);
        if (!app.game.getLane(0).melee[0].getJumping()) throw std::runtime_error("Jump failed.");
        app.key(GLFW_KEY_DOWN);
        if (!app.game.getLane(0).melee[0].getDucking()) throw std::runtime_error("Duck failed.");
        app.key(GLFW_KEY_P);
        app.render(window); // Pause overlay.
        app.key(GLFW_KEY_ENTER);
        if (app.game.getPhase() != 2) throw std::runtime_error("Pause/resume failed.");
        // Populate each visual type; these fixtures are only used by --smoke-test.
        Range ranged; ranged.setPosition(250); app.game.getLane(0).addRange(ranged);
        Defense wall; wall.setPosition(60); app.game.getLane(1).addDefense(wall);
        enemyUpper upper; upper.setPosition(570); app.game.getLane(0).addEnemyUpper(upper);
        enemyLower lower; lower.setPosition(600); app.game.getLane(1).addEnemyLower(lower);
        enemyMelee hard; hard.setPosition(720); app.game.getLane(2).addEnemyMelee(hard);
        app.game.getLane(1).addCollectible(Collectible(320));
    }
    double previous = glfwGetTime();
    int frames = 0;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        double now = glfwGetTime();
        app.game.update(smoke ? 1.0f / 60 : static_cast<float>(now - previous));
        previous = now;
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        app.cursor(window, x, y);
        app.render(window);
        if (smoke && ++frames == 120) {
            glFinish();
            if (capture) saveFrame(window, capture);
            if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL render check failed.");
            std::cout << "GUI smoke check passed: start, skip, placement, jump, duck, pause, resume, rendering.\n";
            break;
        }
        glfwSwapBuffers(window);
    }
    glfwSetWindowUserPointer(window, nullptr);
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    bool smoke = argc > 1 && std::string(argv[1]) == "--smoke-test";
    glfwSetErrorCallback([](int, const char* description) { std::cerr << description << '\n'; });
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    if (smoke) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(int(WIDTH), int(HEIGHT), "Box Battle", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwSetWindowSizeLimits(window, 660, 456, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(smoke ? 0 : 1);
    int result = 1;
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Could not load OpenGL.\n";
    } else {
        try { result = run(window, smoke, smoke && argc > 2 ? argv[2] : nullptr); }
        catch (const std::exception& error) { std::cerr << error.what() << '\n'; }
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
