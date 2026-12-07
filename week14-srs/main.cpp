// 14-апта СӨЖ: «Материалдар стенді»
// Блинн-Фонг, Material/Light құрылымдары, жылтырлық картасы, әлсіреу, прожектор.
//
//   1-қатар (материал):  A B C D E  — x = -4 … 4, shininess 4 … 256
//   2-қатар (қашықтық):  1 2 3 4 5  — z = -2 … -24, материалы бірдей (C)
//   Жарық көзі (ақ куб) x осі бойымен екі қатардың арасында жүреді.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ================================================================ сахна параметрлері
struct MatPreset { float shininess; glm::vec3 spec; const char* name; };
static const MatPreset row1[5] = {
    {  4.0f, glm::vec3(0.1f), "rubber"  },   // A — резеңке
    { 16.0f, glm::vec3(0.3f), "wood"    },   // B — лакталған ағаш
    { 32.0f, glm::vec3(0.6f), "plastic" },   // C — пластик
    {128.0f, glm::vec3(0.9f), "metal"   },   // D — жылтыратылған металл
    {256.0f, glm::vec3(1.0f), "chrome"  },   // E — хром
};
static const MatPreset& row2Mat = row1[2];                   // 2-қатар: C кубының материалы
static const float row2Dist[5] = {2.f, 6.f, 10.f, 16.f, 24.f};

static const glm::vec3 LIGHT_CENTER(0.f, 1.1f, 0.f);         // жарықтың «орта» нүктесі
static const glm::vec3 STAND_CENTER(0.f, 0.8f, -5.f);        // прожектор осы жерге қарайды
static const float ROW_DY = 0.6f;                            // қатарлар жарық деңгейінен ±0.6 биіктікте
static const float LIGHT_AMPLITUDE = 4.5f;                   // x = -4.5 … 4.5
static const float LIGHT_SPEED = 0.35f;                      // рад/с, бір айналым ≈ 18 с
static const float KC = 1.0f, KL = 0.09f, KQ = 0.032f;
static const float CUT_DEG = 12.5f, OUTER_DEG = 17.5f;

// 1-қатар — жоғарғы сөре (жарықтан 0.6 жоғары, 1.2 артта).
static glm::vec3 row1Pos(int i) { return {-4.f + 2.f * i, LIGHT_CENTER.y + ROW_DY, -1.2f}; }
// 2-қатар — еденде, жарықтан 0.6 төмен. z таңдалған: орта нүктеден кубтың центріне дейін дәл d.
static glm::vec3 row2Pos(int i) {
    float d = row2Dist[i];
    return LIGHT_CENTER + glm::vec3(0.f, -ROW_DY, -std::sqrt(d * d - ROW_DY * ROW_DY));
}
static glm::vec3 lightAt(float t) {
    return LIGHT_CENTER + glm::vec3(LIGHT_AMPLITUDE * std::sin(LIGHT_SPEED * t), 0.f, 0.f);
}

// ================================================================ күй
static glm::vec3 camPos(0.f);
static float yaw = -90.f, pitch = 0.f, fov = 45.f;
static bool firstMouse = true, dragging = false;
static double lastX = 0, lastY = 0;

static bool useBlinn = true;       // B
static bool useSpecMap = true;     // M
static bool useAtt = true;         // N
static bool spotMode = false;      // P
static float shinScale = 1.f;      // [ ]  ×0.5 … ×4
static bool lightMoving = true;    // L (кідірту, қосымша)

static glm::vec3 front() {
    return glm::normalize(glm::vec3(std::cos(glm::radians(yaw)) * std::cos(glm::radians(pitch)),
                                    std::sin(glm::radians(pitch)),
                                    std::sin(glm::radians(yaw)) * std::cos(glm::radians(pitch))));
}
static void lookAtPoint(glm::vec3 pos, glm::vec3 target) {
    camPos = pos;
    glm::vec3 d = glm::normalize(target - pos);
    pitch = glm::degrees(std::asin(d.y));
    yaw = glm::degrees(std::atan2(d.z, d.x));
}
static void resetScene() {
    lookAtPoint({2.4f, 3.6f, 6.2f}, {0.0f, 0.9f, -4.0f});
    fov = 45.f;
    useBlinn = useSpecMap = useAtt = true;
    spotMode = false; shinScale = 1.f; lightMoving = true;
}

// ================================================================ енгізу
static void mouse(GLFWwindow*, double x, double y) {
    if (!dragging) return;
    if (firstMouse) { lastX = x; lastY = y; firstMouse = false; return; }
    yaw += float(x - lastX) * .1f;
    pitch = std::clamp(pitch + float(lastY - y) * .1f, -89.f, 89.f);
    lastX = x; lastY = y;
}
static void keys(GLFWwindow* w, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;              // бір басу = бір ауыстыру
    switch (key) {
        case GLFW_KEY_ESCAPE:        glfwSetWindowShouldClose(w, 1); break;
        case GLFW_KEY_B:             useBlinn = !useBlinn; break;
        case GLFW_KEY_M:             useSpecMap = !useSpecMap; break;
        case GLFW_KEY_N:             useAtt = !useAtt; break;
        case GLFW_KEY_P:             spotMode = !spotMode; break;
        case GLFW_KEY_LEFT_BRACKET:  shinScale = std::max(0.5f, shinScale * 0.5f); break;
        case GLFW_KEY_RIGHT_BRACKET: shinScale = std::min(4.0f, shinScale * 2.0f); break;
        case GLFW_KEY_L:             lightMoving = !lightMoving; break;
        case GLFW_KEY_R:             resetScene(); break;
        default: break;
    }
}

// ================================================================ шейдерлер
static unsigned int program(const char* vs, const char* fs) {
    unsigned int p = glCreateProgram();
    for (auto [source, type] : {std::pair<const char*, GLenum>{vs, GL_VERTEX_SHADER}, {fs, GL_FRAGMENT_SHADER}}) {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &source, nullptr); glCompileShader(s);
        int ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[2048]; glGetShaderInfoLog(s, sizeof(log), nullptr, log); throw std::runtime_error(log); }
        glAttachShader(p, s); glDeleteShader(s);
    }
    glLinkProgram(p);
    int ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char log[2048]; glGetProgramInfoLog(p, sizeof(log), nullptr, log); throw std::runtime_error(log); }
    return p;
}

static const char* vertexShader = R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec3 aNormal;
out vec3 FragPos; out vec3 Normal; out vec2 TexCoord;
uniform mat4 model, view, projection;
uniform mat3 normalMatrix;
uniform vec2 uvScale;
void main() {
    FragPos  = vec3(model * vec4(aPos, 1.0));
    Normal   = normalMatrix * aNormal;
    TexCoord = aUV * uvScale;
    gl_Position = projection * view * vec4(FragPos, 1.0);
})";

// Құрылымдар uniform-дардан жоғары жарияланады.
static const char* fragmentShader = R"(
#version 330 core
struct Material {
    sampler2D diffuse;       // 0-бірлік: container.png
    sampler2D specularMap;   // 1-бірлік: container_specular.png
    vec3  specular;          // материалдың айналық шағылдыру күші
    float shininess;
};
struct Light {
    vec3  position;
    vec3  direction;         // прожектор үшін
    float cutOff;            // cos(12.5°)
    float outerCutOff;       // cos(17.5°)
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float constant;          // Kc
    float linear;            // Kl
    float quadratic;         // Kq
};
in vec3 FragPos; in vec3 Normal; in vec2 TexCoord;
out vec4 FragColor;

uniform Material material;
uniform Light light;
uniform vec3 viewPos;
uniform bool useBlinn;
uniform bool useSpecMap;
uniform bool useAttenuation;
uniform bool spotMode;
uniform bool plainFloor;     // еден: текстурасыз біркелкі сұр

void main() {
    vec3 albedo   = plainFloor ? vec3(0.30, 0.31, 0.33) : texture(material.diffuse, TexCoord).rgb;
    vec3 specMask = vec3(1.0);                                   // M өшірулі: бәрі бірдей жылтыр
    if (useSpecMap) specMask = plainFloor ? vec3(0.5) : texture(material.specularMap, TexCoord).rgb;

    vec3 norm     = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);
    vec3 viewDir  = normalize(viewPos - FragPos);

    // ambient
    vec3 ambient = light.ambient * albedo;

    // diffuse (Ламберт)
    float diff   = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = light.diffuse * diff * albedo;

    // specular: Фонг немесе Блинн-Фонг
    float spec;
    if (useBlinn) {
        vec3 halfway = normalize(lightDir + viewDir);            // ҚОСУ, айыру емес
        spec = pow(max(dot(norm, halfway), 0.0), material.shininess);
    } else {
        vec3 reflectDir = reflect(-lightDir, norm);
        spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    }
    if (diff <= 0.0) spec = 0.0;                                 // беттің артқы жағы жарқырамайды
    vec3 specular = light.specular * spec * material.specular * specMask;

    // прожектор: жұмсақ шет (clamp), ambient-ке қолданылмайды
    if (spotMode) {
        float theta     = dot(lightDir, normalize(-light.direction));
        float epsilon   = light.cutOff - light.outerCutOff;
        float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
        diffuse  *= intensity;
        specular *= intensity;
    }

    // әлсіреу: үш құраушыға да
    if (useAttenuation) {
        float d   = length(light.position - FragPos);
        float att = 1.0 / (light.constant + light.linear * d + light.quadratic * d * d);
        ambient  *= att;
        diffuse  *= att;
        specular *= att;
    }

    FragColor = vec4(ambient + diffuse + specular, 1.0);
})";

// Шам кубы: бөлек қарапайым шейдер, сондықтан жарықтанбайды, таза ақ болады.
static const char* lampFragment = R"(
#version 330 core
out vec4 FragColor;
void main() { FragColor = vec4(1.0); })";

// ================================================================ геометрия
// 24 төбе: әр жақтың өз нормалі (13-аптадан, stride 8: позиция, UV, нормаль).
static const float vertices[] = {
    -.5f,-.5f,-.5f,0,0, 0,0,-1,  .5f,-.5f,-.5f,1,0, 0,0,-1,
     .5f, .5f,-.5f,1,1, 0,0,-1, -.5f, .5f,-.5f,0,1, 0,0,-1,
    -.5f,-.5f, .5f,0,0, 0,0, 1,  .5f,-.5f, .5f,1,0, 0,0, 1,
     .5f, .5f, .5f,1,1, 0,0, 1, -.5f, .5f, .5f,0,1, 0,0, 1,
    -.5f,-.5f,-.5f,0,0,-1,0,0, -.5f,-.5f, .5f,1,0,-1,0,0,
    -.5f, .5f, .5f,1,1,-1,0,0, -.5f, .5f,-.5f,0,1,-1,0,0,
     .5f,-.5f,-.5f,0,0, 1,0,0,  .5f,-.5f, .5f,1,0, 1,0,0,
     .5f, .5f, .5f,1,1, 1,0,0,  .5f, .5f,-.5f,0,1, 1,0,0,
    -.5f,-.5f,-.5f,0,0, 0,-1,0, .5f,-.5f,-.5f,1,0, 0,-1,0,
     .5f,-.5f, .5f,1,1, 0,-1,0,-.5f,-.5f, .5f,0,1, 0,-1,0,
    -.5f, .5f,-.5f,0,0, 0, 1,0, .5f, .5f,-.5f,1,0, 0, 1,0,
     .5f, .5f, .5f,1,1, 0, 1,0,-.5f, .5f, .5f,0,1, 0, 1,0
};
static const unsigned int indices[] = {
    0,1,2,2,3,0, 4,5,6,6,7,4, 8,9,10,10,11,8,
    12,13,14,14,15,12, 16,17,18,18,19,16, 20,21,22,22,23,20};

static unsigned int loadTexture(const std::string& path) {
    int tw, th, n; stbi_set_flip_vertically_on_load(1);
    unsigned char* pixels = stbi_load(path.c_str(), &tw, &th, &n, 0);
    if (!pixels) throw std::runtime_error("Texture missing: " + path);
    GLenum fmt = n == 4 ? GL_RGBA : n == 1 ? GL_RED : GL_RGB;
    unsigned int tex; glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, fmt, tw, th, 0, fmt, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D); stbi_image_free(pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}

// Кадрды PPM ретінде сақтау (скриншот пен бейне үшін).
static void capture(const std::string& path, int w, int h) {
    std::vector<unsigned char> data(size_t(w) * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    std::ofstream f(std::filesystem::u8path(path), std::ios::binary);
    if (!f) throw std::runtime_error("Cannot create " + path);
    f << "P6\n" << w << " " << h << "\n255\n";
    for (int y = h - 1; y >= 0; --y) f.write((char*)data.data() + size_t(y) * w * 3, w * 3);
}

// ================================================================ CPU-дағы есептеу (README-мен салыстыру)
// Шейдердегі формулалардың дәл көшірмесі: --report оларды сахнаның нақты сандарымен басып шығарады.
static float attenuation(float d) { return 1.f / (KC + KL * d + KQ * d * d); }
static float spotIntensity(float cosTheta) {
    float cut = std::cos(glm::radians(CUT_DEG)), outer = std::cos(glm::radians(OUTER_DEG));
    return std::clamp((cosTheta - outer) / (cut - outer), 0.f, 1.f);
}
static void report() {
    std::printf("== 1. Shininess row (cos = 0.9) ==\n");
    for (const auto& m : row1)
        std::printf("  %-8s n=%5.0f  0.9^n = %.6g   x spec %.1f = %.6g\n",
                    m.name, m.shininess, std::pow(0.9f, m.shininess), m.spec.x, std::pow(0.9f, m.shininess) * m.spec.x);

    std::printf("\n== 2. Distance row (Kc=%.1f Kl=%.2f Kq=%.3f), light at centre ==\n", KC, KL, KQ);
    float first = 0.f;
    for (int i = 0; i < 5; ++i) {
        float d = glm::length(row2Pos(i) - lightAt(0.f));      // сахнадағы нақты қашықтық
        float a = attenuation(d);
        if (i == 0) first = a;
        std::printf("  cube %d  d=%5.2f  denom=%7.4f  att=%.4f  (first/this = %.2f)\n",
                    i + 1, d, KC + KL * d + KQ * d * d, a, first / a);
    }

    std::printf("\n== 3. Phong vs Blinn-Phong ==\n");
    glm::vec3 N(0, 1, 0), L = glm::normalize(glm::vec3(-0.707f, 0.707f, 0)), V = glm::normalize(glm::vec3(0.966f, 0.259f, 0));
    glm::vec3 R = glm::reflect(-L, N), H = glm::normalize(L + V);
    float rv = glm::dot(R, V), nh = glm::dot(N, H);
    std::printf("  R=(%.3f, %.3f, %.3f)  R.V=%.4f (%.1f deg)\n", R.x, R.y, R.z, rv, glm::degrees(std::acos(rv)));
    std::printf("  H=(%.3f, %.3f, %.3f)  N.H=%.4f (%.1f deg)\n", H.x, H.y, H.z, nh, glm::degrees(std::acos(nh)));
    std::printf("  n=32: Phong %.5f, Blinn %.5f;  equal-look Blinn exponent = %.1f\n",
                std::pow(rv, 32.f), std::pow(nh, 32.f), 32.f * std::log(rv) / std::log(nh));

    std::printf("\n== 4. Last cube (d=24): attenuation off vs on ==\n");
    std::printf("  att=%.4f -> N off makes it %.1fx brighter\n", attenuation(24.f), 1.f / attenuation(24.f));

    std::printf("\n== 5. Spotlight edge (cutOff=cos %.1f, outer=cos %.1f) ==\n", CUT_DEG, OUTER_DEG);
    std::printf("  epsilon = %.5f\n", std::cos(glm::radians(CUT_DEG)) - std::cos(glm::radians(OUTER_DEG)));
    for (float a : {10.f, 15.f, 20.f})
        std::printf("  %4.1f deg  cos=%.5f  intensity=%.4f\n", a, std::cos(glm::radians(a)), spotIntensity(std::cos(glm::radians(a))));
}

// ================================================================ скриншот алдын ала орнатулары
static bool applyPreset(const std::string& p) {
    resetScene();
    lightMoving = false;
    if (p == "stand") return true;
    if (p == "phong" || p == "blinn") {                          // B: жалпақ еденге жанама қарау
        useBlinn = (p == "blinn");
        lookAtPoint({0.f, 1.5f, 7.0f}, {0.f, 0.2f, -2.f});
        return true;
    }
    if (p == "no-specmap")     { useSpecMap = false; return true; }
    if (p == "no-attenuation") { useAtt = false; return true; }
    if (p == "spotlight")      { spotMode = true; return true; }
    if (p == "closeup-E") {                                      // дақ E-нің оң жақ темір жиегіне түседі
        lookAtPoint({6.1f, 3.7f, 1.7f}, row1Pos(4) + glm::vec3(0.2f, 0.f, .5f)); fov = 30.f; return true;
    }
    return false;
}

// ================================================================ main
int main(int argc, char** argv) {
    std::string preset, capturePath, videoDir;
    float fixedTime = 0.f; bool timeGiven = false;
    float videoSeconds = 36.f, videoFps = 15.f, videoSpotAt = 19.f;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--report") { report(); return 0; }
        else if (a == "--preset" && i + 1 < argc) preset = argv[++i];
        else if (a == "--capture" && i + 1 < argc) capturePath = argv[++i];
        else if (a == "--time" && i + 1 < argc) { fixedTime = std::stof(argv[++i]); timeGiven = true; }
        else if (a == "--video" && i + 1 < argc) videoDir = argv[++i];
        else if (a == "--seconds" && i + 1 < argc) videoSeconds = std::stof(argv[++i]);
        else if (a == "--fps" && i + 1 < argc) videoFps = std::stof(argv[++i]);
        else {
            std::cerr << "Usage: cg [--report]\n"
                         "          [--preset stand|phong|blinn|no-specmap|no-attenuation|spotlight|closeup-E]\n"
                         "          [--time seconds] [--capture file.ppm]\n"
                         "          [--video dir [--seconds 36] [--fps 15]]\n";
            return 1;
        }
    }
    resetScene();
    if (!preset.empty() && !applyPreset(preset)) { std::cerr << "Unknown preset\n"; return 1; }
    if (preset == "closeup-E" && !timeGiven) {                  // жарық E кубының алдында
        fixedTime = std::asin(4.f / LIGHT_AMPLITUDE) / LIGHT_SPEED; timeGiven = true;
    }
    const bool offscreen = !capturePath.empty() || !videoDir.empty();
    if (!videoDir.empty()) { resetScene(); std::filesystem::create_directories(std::filesystem::u8path(videoDir)); }

    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    if (!videoDir.empty()) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    int winW = videoDir.empty() ? 1280 : 960, winH = videoDir.empty() ? 720 : 540;
    GLFWwindow* window = glfwCreateWindow(winW, winH, "Week 14 SRS | Material stand", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) { glfwTerminate(); return 1; }
    glfwSwapInterval(offscreen ? 0 : 1);
    glEnable(GL_DEPTH_TEST); glEnable(GL_MULTISAMPLE);
    glfwSetKeyCallback(window, keys);
    glfwSetCursorPosCallback(window, mouse);
    glfwSetMouseButtonCallback(window, [](GLFWwindow*, int button, int action, int) {
        if (button == GLFW_MOUSE_BUTTON_RIGHT) { dragging = action == GLFW_PRESS; firstMouse = true; } });
    glfwSetScrollCallback(window, [](GLFWwindow*, double, double dy) { fov = std::clamp(fov - float(dy), 20.f, 80.f); });

    unsigned int shader, lampShader, diffuseTex, specularTex;
    try {
        shader      = program(vertexShader, fragmentShader);
        lampShader  = program(vertexShader, lampFragment);
        diffuseTex  = loadTexture(std::string(ASSET_DIR) + "/container.png");
        specularTex = loadTexture(std::string(ASSET_DIR) + "/container_specular.png");
    } catch (const std::exception& e) { std::cerr << e.what() << "\n"; glfwTerminate(); return 1; }

    // Бір VAO барлық кубқа (стенд, еден, шам).
    unsigned int vao, vbo, ebo;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo); glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), nullptr); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float))); glEnableVertexAttribArray(2);

    // Жылтырлық картасы ЕКІНШІ бірлікке: material.diffuse -> 0, material.specularMap -> 1.
    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader, "material.diffuse"), 0);
    glUniform1i(glGetUniformLocation(shader, "material.specularMap"), 1);
    // Тұрақты жарық параметрлері.
    glUniform3f(glGetUniformLocation(shader, "light.ambient"), 0.2f, 0.2f, 0.2f);
    glUniform3f(glGetUniformLocation(shader, "light.diffuse"), 1.0f, 1.0f, 1.0f);
    glUniform3f(glGetUniformLocation(shader, "light.specular"), 1.0f, 1.0f, 1.0f);
    glUniform1f(glGetUniformLocation(shader, "light.constant"), KC);
    glUniform1f(glGetUniformLocation(shader, "light.linear"), KL);
    glUniform1f(glGetUniformLocation(shader, "light.quadratic"), KQ);
    glUniform1f(glGetUniformLocation(shader, "light.cutOff"), glm::cos(glm::radians(CUT_DEG)));
    glUniform1f(glGetUniformLocation(shader, "light.outerCutOff"), glm::cos(glm::radians(OUTER_DEG)));

    auto setMaterial = [&](const MatPreset& m) {
        glUniform3fv(glGetUniformLocation(shader, "material.specular"), 1, glm::value_ptr(m.spec));
        glUniform1f(glGetUniformLocation(shader, "material.shininess"), m.shininess * shinScale);
    };

    double previous = glfwGetTime();
    float lightTime = timeGiven ? fixedTime : 0.f;
    int frame = 0, totalFrames = int(videoSeconds * videoFps);
    std::string lastTitle;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        double now = glfwGetTime();
        float dt = std::min(float(now - previous), .05f); previous = now;

        if (!videoDir.empty()) {                                 // бейне: тұрақты қадам
            lightTime = frame / videoFps;
            spotMode = lightTime >= videoSpotAt;                 // ~19 с кейін P «басылады»
        } else if (capturePath.empty()) {
            glm::vec3 f = front(), right = glm::normalize(glm::cross(f, glm::vec3(0, 1, 0)));
            float speed = 4.f * dt;
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camPos += f * speed;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camPos -= f * speed;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camPos -= right * speed;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camPos += right * speed;
            if (lightMoving) lightTime += dt;
        }

        // Ағымдағы күй терезе тақырыбында.
        char title[256];
        std::snprintf(title, sizeof(title),
            "Week 14 SRS | [B] %s | [M] spec map %s | [N] attenuation %s | [P] %s | [ ] shininess x%g",
            useBlinn ? "Blinn-Phong" : "Phong", useSpecMap ? "ON" : "OFF", useAtt ? "ON" : "OFF",
            spotMode ? "spotlight" : "point light", shinScale);
        if (lastTitle != title) { glfwSetWindowTitle(window, title); lastTitle = title; }

        int w, h; glfwGetFramebufferSize(window, &w, &h);
        if (w == 0 || h == 0) continue;
        glViewport(0, 0, w, h);
        glClearColor(.035f, .045f, .065f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::vec3 lightPos = lightAt(lightTime);
        glm::vec3 spotDir = glm::normalize(STAND_CENTER - lightPos);   // жарықпен бірге жаңарады
        glm::mat4 view = glm::lookAt(camPos, camPos + front(), glm::vec3(0, 1, 0));
        glm::mat4 projection = glm::perspective(glm::radians(fov), float(w) / h, .1f, 120.f);

        glUseProgram(shader);
        // viewPos пен жарық позициясы әр кадрда render циклінде беріледі.
        glUniform3fv(glGetUniformLocation(shader, "viewPos"), 1, glm::value_ptr(camPos));
        glUniform3fv(glGetUniformLocation(shader, "light.position"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(shader, "light.direction"), 1, glm::value_ptr(spotDir));
        glUniform1i(glGetUniformLocation(shader, "useBlinn"), useBlinn);
        glUniform1i(glGetUniformLocation(shader, "useSpecMap"), useSpecMap);
        glUniform1i(glGetUniformLocation(shader, "useAttenuation"), useAtt);
        glUniform1i(glGetUniformLocation(shader, "spotMode"), spotMode);
        glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, diffuseTex);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, specularTex);
        glBindVertexArray(vao);

        auto draw = [&](const glm::mat4& model) {
            glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
            glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix3fv(glGetUniformLocation(shader, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrix));
            glUniform2f(glGetUniformLocation(shader, "uvScale"), 1.f, 1.f);
            glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);
        };

        // Еден: C материалымен, текстурасыз.
        glUniform1i(glGetUniformLocation(shader, "plainFloor"), 1);
        setMaterial(row2Mat);
        float floorY = LIGHT_CENTER.y - ROW_DY - 0.5f;          // 2-қатар еденде тұрады
        draw(glm::scale(glm::translate(glm::mat4(1), glm::vec3(0, floorY - .05f, -11.f)), glm::vec3(16.f, .1f, 34.f)));
        glUniform1i(glGetUniformLocation(shader, "plainFloor"), 0);

        // 1-қатар: геометрия бірдей, материал uniform-дары циклде ауысады.
        for (int i = 0; i < 5; ++i) { setMaterial(row1[i]); draw(glm::translate(glm::mat4(1), row1Pos(i))); }
        // 2-қатар: материал бірдей, тек қашықтық өзгереді.
        setMaterial(row2Mat);
        for (int i = 0; i < 5; ++i) draw(glm::translate(glm::mat4(1), row2Pos(i)));

        // Шам: кішкентай ақ куб, бөлек шейдер, сол VAO.
        glUseProgram(lampShader);
        glm::mat4 lampModel = glm::scale(glm::translate(glm::mat4(1), lightPos), glm::vec3(0.2f));
        glm::mat3 ident(1.f);
        glUniformMatrix4fv(glGetUniformLocation(lampShader, "model"), 1, GL_FALSE, glm::value_ptr(lampModel));
        glUniformMatrix4fv(glGetUniformLocation(lampShader, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(lampShader, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix3fv(glGetUniformLocation(lampShader, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(ident));
        glUniform2f(glGetUniformLocation(lampShader, "uvScale"), 1.f, 1.f);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);

        if (!capturePath.empty()) { capture(capturePath, w, h); break; }
        if (!videoDir.empty()) {
            char name[64]; std::snprintf(name, sizeof(name), "/frame%04d.ppm", frame);
            capture(videoDir + name, w, h);
            if (++frame >= totalFrames) break;
            continue;
        }
        glfwSwapBuffers(window);
    }
    glDeleteBuffers(1, &ebo); glDeleteBuffers(1, &vbo); glDeleteVertexArrays(1, &vao);
    glDeleteTextures(1, &diffuseTex); glDeleteTextures(1, &specularTex);
    glDeleteProgram(shader); glDeleteProgram(lampShader);
    glfwDestroyWindow(window); glfwTerminate();
    return 0;
}
