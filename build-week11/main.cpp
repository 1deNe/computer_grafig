// 10-апта: тінтуір, yaw/pitch, invert Y және FOV зумы.
// Бұрынғы апталардағы GLFW + GLAD, GLM, VAO/VBO/EBO құрылымы сақталды.
#define STB_IMAGE_IMPLEMENTATION
#define STBI_WINDOWS_UTF8
#include <stb_image.h>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

const int WIDTH = 1280, HEIGHT = 720;
glm::vec3 camPos(0.0f, 0.0f, 3.0f);
glm::vec3 camFront(0.0f, 0.0f, -1.0f);
glm::vec3 camUp(0.0f, 1.0f, 0.0f);
float yaw = -90.0f, pitch = 0.0f, fov = 45.0f;
double lastX = 640.0, lastY = 360.0;
float sensitivity = 0.03f;
bool firstMouse = true, invertY = false, limitPitch = true;
bool compareLookAt = false;
bool capturedMouse = false;

void setMouseMode(GLFWwindow* window, bool captured) {
    capturedMouse = captured;
    firstMouse = true;
    compareLookAt = false;
    if (glfwRawMouseMotionSupported())
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_FALSE);
    glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (captured && glfwRawMouseMotionSupported())
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    firstMouse = true;
    std::cout << (captured ? "Mouse: captured FPS mode\n" : "Mouse: hold RIGHT button and drag to look\n");
}

void updateFront() {
    yaw = std::fmod(yaw, 360.0f);
    if (limitPitch) pitch = std::clamp(pitch, -89.0f, 89.0f);
    camFront = glm::normalize(glm::vec3(
        std::cos(glm::radians(yaw)) * std::cos(glm::radians(pitch)),
        std::sin(glm::radians(pitch)),
        std::sin(glm::radians(yaw)) * std::cos(glm::radians(pitch))));
}
void mouse_callback(GLFWwindow* window, double x, double y) {
    if (window && (!glfwGetWindowAttrib(window, GLFW_FOCUSED) ||
                   (!capturedMouse && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) != GLFW_PRESS))) {
        firstMouse = true;
        return;
    }
    if (firstMouse) { lastX = x; lastY = y; firstMouse = false; return; }
    const float dx = static_cast<float>(x - lastX);
    const float dy = static_cast<float>(lastY - y);
    lastX = x; lastY = y;
    yaw += dx * sensitivity;
    pitch += (invertY ? -dy : dy) * sensitivity;
    updateFront();
    if (!limitPitch) std::cout << "pitch = " << pitch << '\n';
}
void scroll_callback(GLFWwindow*, double, double y) {
    fov = std::clamp(fov - float(y), 1.0f, 90.0f);
}
void printCamera() {
    std::cout << std::fixed << std::setprecision(6)
      << "camPos = (" << camPos.x << ", " << camPos.y << ", " << camPos.z << ")\n"
      << "camFront = (" << camFront.x << ", " << camFront.y << ", " << camFront.z << ")\n"
      << "yaw = " << yaw << " pitch = " << pitch << " fov = " << fov
      << " length = " << glm::length(camFront) << '\n';
}
bool wireframe = false;
int cubeCount = 16;
float uvScale = 1.0f, uvBase = 1.0f;
int wrapMode = 0;
bool nearest = false, mipmaps = true, blackCube = false;
bool tintEnabled = false, flowEnabled = false;
const GLenum wraps[] = {GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_BORDER};
const char* wrapNames[] = {"REPEAT", "MIRRORED_REPEAT", "CLAMP_TO_EDGE", "CLAMP_TO_BORDER"};
void changeUV(float dt, bool less, bool more) {
    uvScale = std::clamp(uvScale + 2.0f * dt * (int(more)-int(less)), 0.5f, 8.0f);
}


const char* vertexSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
out vec2 vTexCoord;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vTexCoord = aTexCoord;
}
)";
const char* fragmentSrc = R"(
#version 330 core
in vec2 vTexCoord;
out vec4 FragColor;
uniform sampler2D ourTexture;
uniform float uvScale;
uniform float uvBase;
uniform vec3 tint;
uniform float flow;
void main() {
    FragColor = texture(ourTexture, vTexCoord * uvBase * uvScale + vec2(0.0, flow)) * vec4(tint, 1.0);
}
)";

// Әр беттің өз түсі бар: тереңдік пен камераның қозғалысы анық көрінеді.
// 24 indexed vertices: position (3) + UV (2), six independent faces.
const float vertices[] = {
    -.5f, -.5f, -.5f, 0.f, 0.f,
    .5f, -.5f, -.5f, 1.f, 0.f,
    .5f, .5f, -.5f, 1.f, 1.f,
    -.5f, .5f, -.5f, 0.f, 1.f,
    -.5f, -.5f, .5f, 0.f, 0.f,
    .5f, -.5f, .5f, 1.f, 0.f,
    .5f, .5f, .5f, 1.f, 1.f,
    -.5f, .5f, .5f, 0.f, 1.f,
    -.5f, -.5f, -.5f, 0.f, 0.f,
    -.5f, -.5f, .5f, 1.f, 0.f,
    -.5f, .5f, .5f, 1.f, 1.f,
    -.5f, .5f, -.5f, 0.f, 1.f,
    .5f, -.5f, -.5f, 0.f, 0.f,
    .5f, -.5f, .5f, 1.f, 0.f,
    .5f, .5f, .5f, 1.f, 1.f,
    .5f, .5f, -.5f, 0.f, 1.f,
    -.5f, -.5f, -.5f, 0.f, 0.f,
    .5f, -.5f, -.5f, 1.f, 0.f,
    .5f, -.5f, .5f, 1.f, 1.f,
    -.5f, -.5f, .5f, 0.f, 1.f,
    -.5f, .5f, -.5f, 0.f, 0.f,
    .5f, .5f, -.5f, 1.f, 0.f,
    .5f, .5f, .5f, 1.f, 1.f,
    -.5f, .5f, .5f, 0.f, 1.f,
};
const unsigned int indices[] = {
     0, 1, 2,  2, 3, 0,    4, 5, 6,  6, 7, 4,
     8, 9,10, 10,11, 8,   12,13,14, 14,15,12,
    16,17,18, 18,19,16,   20,21,22, 22,23,20
};
// Бірінші бес куб: z = 0 ... -4. Кеңейтілген сахна: z = 0 ... -15.
const glm::vec3 cubePositions[] = {
    {0.0f,0.0f,0.0f}, {-1.7f,0.0f,-1.0f}, {1.7f,0.0f,-2.0f},
    {-1.7f,0.0f,-3.0f}, {1.7f,0.0f,-4.0f}, {-2.0f,0.0f,-6.0f},
    {1.8f,0.0f,-8.0f}, {-1.8f,0.0f,-10.0f}, {2.0f,0.0f,-12.0f},
    {0.0f,0.0f,-15.0f},
    {-6,0,-38}, {-3,0,-40}, {0,0,-42}, {3,0,-39}, {6,0,-41}, {9,0,-43}
};

unsigned int makeShader(const char* vertex, const char* fragment) {
    unsigned int shaders[2] = {};
    const char* sources[] = {vertex, fragment};
    const GLenum types[] = {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER};
    for (int i = 0; i < 2; ++i) {
        shaders[i] = glCreateShader(types[i]);
        glShaderSource(shaders[i], 1, &sources[i], nullptr);
        glCompileShader(shaders[i]);
        int ok = 0;
        glGetShaderiv(shaders[i], GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[4096] = {};
            glGetShaderInfoLog(shaders[i], sizeof(log), nullptr, log);
            std::cerr << "Shader compilation error:\n" << log << '\n';
            for (auto id : shaders) if (id) glDeleteShader(id);
            return 0;
        }
    }
    unsigned int program = glCreateProgram();
    for (auto id : shaders) glAttachShader(program, id);
    glLinkProgram(program);
    for (auto id : shaders) glDeleteShader(id);
    int ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096] = {};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::cerr << "Program link error:\n" << log << '\n';
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

void resetCamera() {
    camPos = glm::vec3(0.0f, 0.0f, 3.0f);
    camFront = glm::vec3(0.0f, 0.0f, -1.0f);
    camUp = glm::vec3(0.0f, 1.0f, 0.0f);
    compareLookAt = false;
    yaw = -90; pitch = 0; fov = 45; firstMouse = true; limitPitch = true;
    invertY = false;
}

// Пернетақтадан бөлек функция: dt және бағыттарды жеке тексеруге болады.
void moveCamera(float dt, bool w, bool s, bool a, bool d,
                bool up, bool down, bool sprint) {
    float speed = 1.5f * dt;
    if (sprint) speed *= 2.0f;
    const glm::vec3 right = glm::normalize(glm::cross(camFront, camUp));
    glm::vec3 movement(0.0f);
    if (w) movement += camFront;
    if (s) movement -= camFront;
    if (a) movement -= right;
    if (d) movement += right;
    // Әлемнің Y осін таңдадық: жоғары әрқашан әлемнің жоғарысы болады.
    if (up) movement += glm::vec3(0.0f, 1.0f, 0.0f);
    if (down) movement -= glm::vec3(0.0f, 1.0f, 0.0f);
    const float movementLength = glm::length(movement);
    if (movementLength > 1.0f) movement /= movementLength;
    camPos += speed * movement;
    const float distance = glm::length(camPos);
    if (distance > 80.0f) camPos *= 80.0f / distance;
}

void processInput(GLFWwindow* window, float dt) {
    const auto held = [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    if (held(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(window, GLFW_TRUE);
    changeUV(dt, held(GLFW_KEY_LEFT_BRACKET), held(GLFW_KEY_RIGHT_BRACKET));
    moveCamera(dt, held(GLFW_KEY_W), held(GLFW_KEY_S), held(GLFW_KEY_A), held(GLFW_KEY_D),
               held(GLFW_KEY_SPACE), held(GLFW_KEY_LEFT_CONTROL), held(GLFW_KEY_LEFT_SHIFT));
}

// Бір рет басылатын әрекеттер: P консольді әр кадрда толтырмайды.
void onKey(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_F3) wrapMode = (wrapMode + 1) % 4;
    if (key == GLFW_KEY_F4) nearest = !nearest;
    if (key == GLFW_KEY_F5) mipmaps = !mipmaps;
    if (key == GLFW_KEY_F6) blackCube = !blackCube;
    if (key == GLFW_KEY_T) tintEnabled = !tintEnabled;
    if (key == GLFW_KEY_Y) flowEnabled = !flowEnabled;
    if (key == GLFW_KEY_6) cubeCount = 16;
    if (key == GLFW_KEY_F7) { uvBase = 1; uvScale = 2; }
    if (key == GLFW_KEY_F8) { uvBase = .1f; uvScale = 1; fov = 8; }
    if (key == GLFW_KEY_F9) { uvBase = 1; uvScale = 1; fov = 45; }
    if (key == GLFW_KEY_F2 && window) setMouseMode(window, !capturedMouse);
    if (key == GLFW_KEY_R) resetCamera();
    if (key == GLFW_KEY_P) printCamera();
    if (key == GLFW_KEY_I) { invertY = !invertY; std::cout << "invertY = " << invertY << '\n'; }
    if (key == GLFW_KEY_1) sensitivity = 0.03f;
    if (key == GLFW_KEY_2) sensitivity = 0.1f;
    if (key == GLFW_KEY_3) sensitivity = 0.5f;
    if (key == GLFW_KEY_B) { limitPitch = !limitPitch; updateFront(); std::cout << "pitch limit = " << limitPitch << '\n'; }
    if (key == GLFW_KEY_O) {
        compareLookAt = !compareLookAt;
        std::cout << "LookAt target: " << (compareLookAt ? "origin (comparison)" : "camPos + camFront") << '\n';
    }
    if (key == GLFW_KEY_5) cubeCount = 5;
    if (key == GLFW_KEY_0) cubeCount = 10;
    if (key == GLFW_KEY_TAB) wireframe = !wireframe;
}

glm::mat4 cameraView() {
    if (compareLookAt) {
        // Тек 1-тапсырмадағы салыстыру үшін. R негізгі дұрыс режимді қайтарады.
        // eye == target немесе up-пен параллель бағыт LookAt-ты бұзады.
        glm::vec3 direction = -camPos;
        if (glm::length(direction) < 0.0001f) direction = camFront;
        glm::vec3 up = camUp;
        if (glm::length(glm::cross(direction, up)) < 0.0001f)
            up = glm::vec3(0.0f, 0.0f, 1.0f);
        return glm::lookAt(camPos, camPos + direction, up);
    }
    return glm::lookAt(camPos, camPos + camFront, camUp);
}

void onResize(GLFWwindow*, int width, int height) { glViewport(0, 0, width, height); }

// PPM скриншот: графиканы тексеру үшін --capture preview.ppm.
void captureFrame(const std::string& path, int width, int height) {
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    std::ofstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot save screenshot: " + path);
    file << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = height - 1; y >= 0; --y)
        file.write(reinterpret_cast<const char*>(pixels.data() + static_cast<size_t>(y) * width * 3), width * 3);
    if (!file) throw std::runtime_error("Screenshot write failed: " + path);
}


unsigned int loadTexture(const char* path, bool generateMips = true) {
    stbi_set_flip_vertically_on_load(true);
    int w=0,h=0,n=0;
    unsigned char* data = stbi_load(path, &w, &h, &n, 0);
    if (!data) throw std::runtime_error(std::string("Cannot load: ")+path+" : "+stbi_failure_reason());
    const GLenum formats[] = {0, GL_RED, GL_RG, GL_RGB, GL_RGBA};
    unsigned int id=0; glGenTextures(1,&id); glBindTexture(GL_TEXTURE_2D,id);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,formats[n],w,h,0,formats[n],GL_UNSIGNED_BYTE,data);
    if (n <= 2) {
        const GLint swizzle[] = {GL_RED,GL_RED,GL_RED,n==2 ? GL_GREEN : GL_ONE};
        glTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_RGBA,swizzle);
    }
    if (generateMips) glGenerateMipmap(GL_TEXTURE_2D);
    glPixelStorei(GL_UNPACK_ALIGNMENT,4);
    stbi_image_free(data);
    std::cout << path << "  " << w << "x" << h << "  channels: " << n << '\n';
    return id;
}
void textureParameters() {
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wraps[wrapMode]);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wraps[wrapMode]);
    const float border[] = {1,0,0,1};
    glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,border);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,nearest ? GL_NEAREST : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,(mipmaps || blackCube) ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
}

int main(int argc, char** argv) {
    int frameLimit = 0;
    std::string capturePath, preset, texturePath = std::string(ASSET_DIR) + "/container.png";
    bool invalidMag = false;
    try {
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--frames" && i + 1 < argc) {
                frameLimit = std::stoi(argv[++i]);
                if (frameLimit <= 0) throw std::runtime_error("--frames must be positive");
            } else if (arg == "--capture" && i + 1 < argc) capturePath = argv[++i];
            else if (arg == "--preset" && i + 1 < argc) preset = argv[++i];
            else if (arg == "--texture" && i+1 < argc) texturePath = argv[++i];
            else if (arg == "--ten-cubes") cubeCount = 10;
            else throw std::runtime_error("Usage: week11 [--frames N] [--capture image.ppm] [--ten-cubes]");
        }
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
    if (!preset.empty()) {
        if (preset == "repeat" || preset == "mirrored" || preset == "clamp-edge" || preset == "clamp-border") {
            uvScale=2;
            wrapMode = preset=="repeat" ? 0 : preset=="mirrored" ? 1 : preset=="clamp-edge" ? 2 : 3;
        } else if (preset == "nearest" || preset == "linear") {
            uvBase=.1f; fov=8; nearest=preset=="nearest";
        } else if (preset == "no-mipmap" || preset == "mipmap") {
            camPos={2,1,-29}; pitch=-5; updateFront(); mipmaps=preset=="mipmap";
        } else if (preset == "black-cube") blackCube=true;
        else if (preset == "invalid-mag") invalidMag=true;
        else if (preset == "uv4") uvScale=4;
        else if (preset != "basic") { std::cerr << "Unknown preset\n"; return 1; }
    }
    glfwSetErrorCallback([](int code, const char* text) { std::cerr << "GLFW " << code << ": " << text << '\n'; });
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Week 11 | Camera / LookAt", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        std::cerr << "GLAD initialization failed\n";
        glfwDestroyWindow(window); glfwTerminate(); return 1;
    }
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, onResize);
    glfwSetKeyCallback(window, onKey);
    if (capturePath.empty()) {
        setMouseMode(window, false);
        glfwSetCursorPosCallback(window, mouse_callback);
        glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int button, int action, int) {
            if (button != GLFW_MOUSE_BUTTON_RIGHT || capturedMouse) return;
            firstMouse = true;
            if (action == GLFW_PRESS) {
                compareLookAt = false;
                glfwGetCursorPos(w, &lastX, &lastY);
                firstMouse = false;
            }
        });
    }
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetWindowFocusCallback(window, [](GLFWwindow*, int) { firstMouse = true; });
    glEnable(GL_DEPTH_TEST);
    const unsigned int shader = makeShader(vertexSrc, fragmentSrc);
    if (!shader) { glfwDestroyWindow(window); glfwTerminate(); return 1; }
    unsigned int texture=0, incompleteTexture=0;
    try {
        texture=loadTexture(texturePath.c_str());
        incompleteTexture=loadTexture(texturePath.c_str(), false);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        if (texture) glDeleteTextures(1,&texture);
        glDeleteProgram(shader); glfwDestroyWindow(window); glfwTerminate(); return 1;
    }
    glBindTexture(GL_TEXTURE_2D,texture); textureParameters();
    if (invalidMag) {
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        GLenum error=glGetError(); GLint actual=0;
        glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,&actual);
        std::cout << "Invalid MAG: glGetError=" << error << " (expected 1280), preserved MAG=" << actual << '\n';
        if (error != GL_INVALID_ENUM || actual != GL_LINEAR) return 2;
    }
    unsigned int vao, vbo, ebo;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo); glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    const int modelLoc = glGetUniformLocation(shader, "model");
    const int viewLoc = glGetUniformLocation(shader, "view");
    const int projectionLoc = glGetUniformLocation(shader, "projection");
    std::cout << "OpenGL: " << glGetString(GL_VERSION) << '\n'
              << "WASD move | Space/Left Ctrl up/down | Left Shift sprint\n"
              << "Right mouse drag: look | F2: capture mode | Wheel zoom | I invert Y | 1/2/3 sensitivity | B pitch limit | O compare LookAt | R reset | P state | 5/0 five/ten cubes | Tab wireframe | Esc exit\n";
    double previous = glfwGetTime(), fpsTimer = previous;
    int frameCount = 0, totalFrames = 0, result = 0;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        const double now = glfwGetTime();
        // Терезені ауыстырғаннан не кідірістен кейін бір кадрда алыс секірмеу.
        const float dt = std::min(static_cast<float>(now - previous), 0.05f);
        previous = now;
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0) { glfwWaitEventsTimeout(0.05); continue; }
        if (glfwGetWindowAttrib(window, GLFW_FOCUSED)) processInput(window, dt);
        glViewport(0, 0, width, height);
        glClearColor(0.065f, 0.085f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shader);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,blackCube ? incompleteTexture : texture);
        textureParameters();
        glUniform1i(glGetUniformLocation(shader,"ourTexture"),0);
        glUniform1f(glGetUniformLocation(shader,"uvScale"),uvScale);
        glUniform1f(glGetUniformLocation(shader,"uvBase"),uvBase);
        glUniform1f(glGetUniformLocation(shader,"flow"),flowEnabled ? float(now)*.1f : 0.f);
        glUniform3f(glGetUniformLocation(shader,"tint"),1.f,tintEnabled ? .65f+.35f*std::sin(float(now)) : 1.f,1.f);
        // View әр кадрда камераның ЖАҢА орнымен қайта есептеледі.
        const glm::mat4 view = cameraView();
        const glm::mat4 projection = glm::perspective(glm::radians(fov),
            static_cast<float>(width) / height, 0.1f, 100.0f);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
        glBindVertexArray(vao);
        for (int i = 0; i < cubeCount; ++i) {
            // Модель статикалық: камера қозғалғанда кубтардың орны өзгермейді.
            glm::mat4 model = glm::translate(glm::mat4(1.0f), cubePositions[i]);
            model = glm::rotate(model, glm::radians(12.0f * i), glm::normalize(glm::vec3(1.0f, 0.3f, 0.5f)));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);
        }
        if (!capturePath.empty()) {
            try { captureFrame(capturePath, width, height); capturePath.clear(); }
            catch (const std::exception& e) { std::cerr << e.what() << '\n'; result = 1; break; }
        }
        if (const auto error = glGetError(); error != GL_NO_ERROR) {
            std::cerr << "OpenGL error: " << error << '\n'; result = 1; break;
        }
        glfwSwapBuffers(window);
        ++frameCount; ++totalFrames;
        if (now - fpsTimer >= 1.0) {
            const std::string title = "Week 11 | " + std::string(capturedMouse ? "FPS mouse" : "Hold RIGHT mouse to look")
                + " | " + std::string(compareLookAt ? "LookAt: origin" : "LookAt: camPos + camFront")
                + " | yaw: " + std::to_string(yaw) + " pitch: " + std::to_string(pitch) + " fov: " + std::to_string(fov)
                + " | UV: " + std::to_string(uvScale*uvBase) + " | " + wrapNames[wrapMode]
                + (nearest ? " NEAREST" : " LINEAR") + (mipmaps ? " MIP" : " NO MIP") + (blackCube ? " INCOMPLETE" : "")
                + " | cubes: " + std::to_string(cubeCount) + " | FPS: " + std::to_string(frameCount);
            glfwSetWindowTitle(window, title.c_str());
            frameCount = 0; fpsTimer = now;
        }
        if (frameLimit > 0 && totalFrames >= frameLimit) break;
    }
    glDeleteVertexArrays(1, &vao); glDeleteBuffers(1, &vbo); glDeleteBuffers(1, &ebo);
    glDeleteTextures(1,&texture); glDeleteTextures(1,&incompleteTexture);
    glDeleteProgram(shader);
    glfwDestroyWindow(window); glfwTerminate();
    return result;
}
