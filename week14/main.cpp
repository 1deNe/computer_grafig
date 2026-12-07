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

// ---------------------------------------------------------------- state
static glm::vec3 camPos(2.2f, 1.4f, 3.6f);
static float yaw=-120.f, pitch=-18.f, fov=45.f;
static bool firstMouse=true, dragging=false;
static double lastX=0, lastY=0;

static bool useBlinn=true;          // 1-тапсырма: B
static float shininess=32.f;        // 2-тапсырма: [ ]
static bool lightMoving=true;       // 3-тапсырма: L (кідірту)
static int attSet=3;                // 4-тапсырма: 1,2,3 (7/20/100), 4 = әдепкі 50
static bool cubeRow=false;          // 4-тапсырма: N, z=0..-40 бойындағы 9 куб
static bool fixedLightOn=false; static glm::vec3 fixedLight(0.f);
static int specMode=0;              // 5-тапсырма: M (0 карта, 1 картасыз, 2 терістелген)
static int materialPreset=0;        // Қ1: F1/F2/F3 (0 = контейнер)
static bool colorLight=false;       // Қ2: C
static bool twoLights=false;        // Қ3: T
static bool spotlight=false;        // Қ4: G

struct AttSet {float dist,Kc,Kl,Kq;};
static const AttSet attSets[]={{7,1.f,.7f,1.8f},{20,1.f,.22f,.20f},{100,1.f,.045f,.0075f},{50,1.f,.09f,.032f}};
struct MaterialPreset {const char* name; glm::vec3 specular; float shininess;};
static const MaterialPreset presets[]={
    {"container",{1.f,1.f,1.f},32.f},{"rubber",{.1f,.1f,.1f},4.f},
    {"plastic",{.6f,.6f,.6f},32.f},{"chrome",{1.f,1.f,1.f},128.f}};

static glm::vec3 front() {
    return glm::normalize(glm::vec3(cos(glm::radians(yaw))*cos(glm::radians(pitch)),
        sin(glm::radians(pitch)),sin(glm::radians(yaw))*cos(glm::radians(pitch))));
}
static void lookAtPoint(glm::vec3 pos,glm::vec3 target) {
    camPos=pos; glm::vec3 d=glm::normalize(target-pos);
    pitch=glm::degrees(std::asin(d.y)); yaw=glm::degrees(std::atan2(d.z,d.x));
}
static void resetScene() {
    camPos={2.2f,1.4f,3.6f}; lookAtPoint(camPos,{0.f,0.f,0.f}); fov=45.f;
    useBlinn=true; shininess=32.f; lightMoving=true; attSet=3; cubeRow=false; specMode=0;
    materialPreset=0; colorLight=twoLights=spotlight=false;
}
static void mouse(GLFWwindow*,double x,double y) {
    if (!dragging) return;
    if (firstMouse) {lastX=x;lastY=y;firstMouse=false;return;}
    yaw+=float(x-lastX)*.1f; pitch=std::clamp(pitch+float(lastY-y)*.1f,-89.f,89.f);
    lastX=x;lastY=y;
}
static void keys(GLFWwindow* w,int key,int,int action,int) {
    if (action!=GLFW_PRESS) return;
    if (key==GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w,1);
    if (key>=GLFW_KEY_1&&key<=GLFW_KEY_4) attSet=key-GLFW_KEY_1;
    if (key==GLFW_KEY_N) cubeRow=!cubeRow;
    if (key==GLFW_KEY_L) lightMoving=!lightMoving;
    if (key==GLFW_KEY_M) specMode=(specMode+1)%3;
    if (key>=GLFW_KEY_F1&&key<=GLFW_KEY_F3) {materialPreset=key-GLFW_KEY_F1+1;shininess=presets[materialPreset].shininess;}
    if (key==GLFW_KEY_F4) {materialPreset=0;shininess=32.f;}
    if (key==GLFW_KEY_C) colorLight=!colorLight;
    if (key==GLFW_KEY_T) twoLights=!twoLights;
    if (key==GLFW_KEY_G) spotlight=!spotlight;
    if (key==GLFW_KEY_R) resetScene();
}

// ---------------------------------------------------------------- shaders
static unsigned int program(const char* vs,const char* fs) {
    unsigned int p=glCreateProgram();
    for (auto [source,type] : {std::pair<const char*,GLenum>{vs,GL_VERTEX_SHADER},{fs,GL_FRAGMENT_SHADER}}) {
        unsigned int s=glCreateShader(type);glShaderSource(s,1,&source,nullptr);glCompileShader(s);
        int ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
        if (!ok) {char log[2048];glGetShaderInfoLog(s,sizeof(log),nullptr,log);throw std::runtime_error(log);}
        glAttachShader(p,s);glDeleteShader(s);
    }
    glLinkProgram(p);int ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if (!ok) {char log[2048];glGetProgramInfoLog(p,sizeof(log),nullptr,log);throw std::runtime_error(log);}
    return p;
}
static const char* vertexShader=R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec3 aNormal;
out vec3 FragPos; out vec3 Normal; out vec2 vTexCoord;
uniform mat4 model,view,projection;
uniform mat3 normalMatrix;
uniform vec2 uvScale;
void main() {
    FragPos=vec3(model*vec4(aPos,1.0));
    Normal=normalMatrix*aNormal;
    vTexCoord=aUV*uvScale;
    gl_Position=projection*view*vec4(FragPos,1.0);
})";
// Құрылымдар uniform-нан ЖОҒАРЫ жарияланады (2-жиі кететін қате).
static const char* fragmentShader=R"(
#version 330 core
struct Material {
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float shininess;
};
struct Light {
    vec3  position;
    vec3  ambient;
    vec3  diffuse;
    vec3  specular;
    float Kc, Kl, Kq;
};
in vec3 FragPos; in vec3 Normal; in vec2 vTexCoord;
out vec4 FragColor;
uniform sampler2D diffuseMap;
uniform sampler2D specularMap;
uniform vec3 viewPos;
uniform Material material;
uniform Light light;
uniform Light light2;
uniform bool useBlinn;
uniform bool useLight2;
uniform int specMode;               // 0 карта, 1 vec3(1.0), 2 терістелген
uniform bool spotOn;                // Қ4
uniform bool plainFloor;            // еден: біркелкі сұр, біркелкі жылтыр
uniform vec3 spotDir;
uniform float spotCut, spotOuter;

vec3 shade(Light L, vec3 norm, vec3 viewDir, vec3 albedo, vec3 specMap, bool isSpot) {
    vec3 lightDir=normalize(L.position-FragPos);
    vec3 ambient=L.ambient*material.ambient;
    float diff=max(dot(norm,lightDir),0.0);
    vec3 diffuse=L.diffuse*(diff*material.diffuse);
    float spec;
    if (useBlinn) {
        vec3 halfway=normalize(lightDir+viewDir);          // қосу, айыру емес
        spec=pow(max(dot(norm,halfway),0.0),material.shininess);
    } else {
        vec3 reflectDir=reflect(-lightDir,norm);
        spec=pow(max(dot(reflectDir,viewDir),0.0),material.shininess);
    }
    if (diff<=0.0) spec=0.0;                                // беттің артқы жағы жарқырамайды
    vec3 specular=L.specular*spec*material.specular*specMap;
    if (isSpot) {
        float theta=dot(lightDir,normalize(-spotDir));
        float k=smoothstep(spotOuter,spotCut,theta);        // конус шеті жұмсақ
        diffuse*=k; specular*=k;
    }
    float d=length(L.position-FragPos);
    float att=1.0/(L.Kc+L.Kl*d+L.Kq*d*d);
    ambient*=att; diffuse*=att; specular*=att;              // үшеуіне де
    // ambient/diffuse заттың түсін алады, specular — жарықтың түсін (ақ дақ).
    return (ambient+diffuse)*albedo+specular;
}
void main() {
    vec3 norm=normalize(Normal);
    vec3 viewDir=normalize(viewPos-FragPos);
    vec3 specMap=texture(specularMap,vTexCoord).rgb;
    if (specMode==1) specMap=vec3(1.0);                     // а) картасыз
    else if (specMode==2) specMap=vec3(1.0)-specMap;        // ә) терістелген
    if (plainFloor) specMap=vec3(0.8);
    vec4 texel=plainFloor?vec4(0.2,0.21,0.23,1.0):texture(diffuseMap,vTexCoord);
    vec3 result=shade(light,norm,viewDir,texel.rgb,specMap,spotOn);
    if (useLight2) result+=shade(light2,norm,viewDir,texel.rgb,specMap,false);
    FragColor=vec4(result,texel.a);
})";
static const char* lampFragment=R"(
#version 330 core
out vec4 FragColor;
uniform vec3 lampColor;
void main() { FragColor=vec4(lampColor,1.0); })";

// ---------------------------------------------------------------- geometry
// 24 бөлек төбе: әр жақтың өз нормалі (13-аптадан, stride 8).
static const float vertices[]={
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
static const unsigned int indices[]={
    0,1,2,2,3,0, 4,5,6,6,7,4, 8,9,10,10,11,8,
    12,13,14,14,15,12, 16,17,18,18,19,16, 20,21,22,22,23,20};

static unsigned int loadTexture(const char* path) {
    int tw,th,n;stbi_set_flip_vertically_on_load(1);
    unsigned char* pixels=stbi_load(path,&tw,&th,&n,0);
    if(!pixels) throw std::runtime_error(std::string("Texture missing: ")+path);
    GLenum fmt=n==4?GL_RGBA:n==1?GL_RED:GL_RGB;
    unsigned int tex;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,fmt,tw,th,0,fmt,GL_UNSIGNED_BYTE,pixels);
    glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(pixels);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    return tex;
}
static void capture(const std::string& path,int w,int h) {
    std::vector<unsigned char> data(size_t(w)*h*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,data.data());
    std::ofstream f(std::filesystem::u8path(path),std::ios::binary);
    if (!f) throw std::runtime_error("Cannot create screenshot");
    f<<"P6\n"<<w<<" "<<h<<"\n255\n";
    for(int y=h-1;y>=0;--y) f.write((char*)data.data()+size_t(y)*w*3,w*3);
}
static void setLight(unsigned int s,const char* name,glm::vec3 pos,glm::vec3 color,const AttSet& a) {
    auto loc=[&](const char* m){return glGetUniformLocation(s,(std::string(name)+"."+m).c_str());};
    glUniform3fv(loc("position"),1,glm::value_ptr(pos));
    glm::vec3 amb=color*.2f,dif=color*.8f;
    glUniform3fv(loc("ambient"),1,glm::value_ptr(amb));
    glUniform3fv(loc("diffuse"),1,glm::value_ptr(dif));
    glUniform3fv(loc("specular"),1,glm::value_ptr(color));
    glUniform1f(loc("Kc"),a.Kc);glUniform1f(loc("Kl"),a.Kl);glUniform1f(loc("Kq"),a.Kq);
}
static bool applyPreset(const std::string& p,float& fixedTime) {
    // Скриншоттар үшін тұрақты көріністер: жарық, камера және уақыт бекітіледі.
    resetScene(); lightMoving=false; fixedTime=fixedTime<0?0.f:fixedTime;
    if(p=="basic"||p=="no-specmap"||p=="inverted-specmap"||p=="shin-2"||p=="shin-32"||p=="shin-256") {
        fixedLightOn=true; fixedLight={.11f,.09f,1.1f}; fov=28.f;   // дақ оң жақ темір жиекке түседі
        if(p=="no-specmap")specMode=1;
        if(p=="inverted-specmap")specMode=2;
        if(p=="shin-2")shininess=2;
        if(p=="shin-256")shininess=256;
    }
    else if(p=="phong"||p=="blinn"){                                // еденге жанама қарау
        useBlinn=p=="blinn"; shininess=8;
        fixedLightOn=true; fixedLight={0.f,.6f,1.8f};
        lookAtPoint({0.f,.3f,5.f},{0.f,-.3f,-2.f});
    }
    else if(p=="moving"){}
    else if(p=="att-7"||p=="att-20"||p=="att-100"){
        cubeRow=true;attSet=p=="att-7"?0:p=="att-20"?1:2;
        lookAtPoint({2.6f,2.2f,4.f},{0.f,-.3f,-12.f});
    }
    else return false;
    return true;
}

int main(int argc,char** argv) {
    std::string preset,capturePath;float fixedTime=-1;
    float shinArg=-1;bool camArgs=false;glm::vec3 camArg(0.f),camTarget(0.f);
    for(int i=1;i<argc;++i) {
        std::string a=argv[i];
        if(a=="--preset"&&i+1<argc)preset=argv[++i];
        else if(a=="--capture"&&i+1<argc)capturePath=argv[++i];
        else if(a=="--time"&&i+1<argc)fixedTime=std::stof(argv[++i]);
        else if(a=="--light"&&i+3<argc){fixedLightOn=true;for(int k=0;k<3;++k)fixedLight[k]=std::stof(argv[++i]);}
        else if(a=="--shininess"&&i+1<argc)shinArg=std::stof(argv[++i]);
        else if(a=="--camera"&&i+6<argc){camArgs=true;for(int k=0;k<3;++k)camArg[k]=std::stof(argv[++i]);for(int k=0;k<3;++k)camTarget[k]=std::stof(argv[++i]);}
        else {std::cerr<<"Usage: cg [--preset basic|phong|blinn|shin-2|shin-32|shin-256|moving|att-7|att-20|att-100|no-specmap|inverted-specmap] [--capture file.ppm] [--time seconds]\n";return 1;}
    }
    resetScene();
    if(!preset.empty()&&!applyPreset(preset,fixedTime)){std::cerr<<"Unknown preset\n";return 1;}
    if(camArgs)lookAtPoint(camArg,camTarget);
    if(shinArg>0)shininess=std::clamp(shinArg,2.f,256.f);
    if(!glfwInit())return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    if(!capturePath.empty())glfwWindowHint(GLFW_SAMPLES,4);
    GLFWwindow* window=glfwCreateWindow(1280,720,"Week 14 | Blinn-Phong",nullptr,nullptr);
    if(!window){glfwTerminate();return 1;}
    glfwMakeContextCurrent(window);
    if(!gladLoadGL((GLADloadfunc)glfwGetProcAddress)){glfwTerminate();return 1;}
    glfwSwapInterval(1);glEnable(GL_DEPTH_TEST);glEnable(GL_MULTISAMPLE);
    glfwSetKeyCallback(window,keys);
    glfwSetCursorPosCallback(window,mouse);
    glfwSetMouseButtonCallback(window,[](GLFWwindow*,int button,int action,int){
        if(button==GLFW_MOUSE_BUTTON_RIGHT){dragging=action==GLFW_PRESS;firstMouse=true;}});
    glfwSetScrollCallback(window,[](GLFWwindow*,double,double dy){fov=std::clamp(fov-float(dy),20.f,80.f);});
    unsigned int shader,lampShader,diffuseTex,specularTex;
    try {
        shader=program(vertexShader,fragmentShader);
        lampShader=program(vertexShader,lampFragment);
        diffuseTex=loadTexture((std::string(ASSET_DIR)+"/container.png").c_str());
        specularTex=loadTexture((std::string(ASSET_DIR)+"/container_specular.png").c_str());
    } catch(const std::exception& e){std::cerr<<e.what()<<"\n";glfwTerminate();return 1;}
    unsigned int vao,vbo,ebo;glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glGenBuffers(1,&ebo);
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(indices),indices,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(5*sizeof(float)));glEnableVertexAttribArray(2);
    // Әр sampler өз бірлігіне: diffuseMap -> 0, specularMap -> 1.
    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader,"diffuseMap"),0);
    glUniform1i(glGetUniformLocation(shader,"specularMap"),1);

    double previous=glfwGetTime(); float lightTime=fixedTime>=0?fixedTime:0.f;
    bool bWas=false; std::string lastTitle;
    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();double now=glfwGetTime();float dt=std::min(float(now-previous),.05f);previous=now;
        if(capturePath.empty()){
            glm::vec3 f=front(),right=glm::normalize(glm::cross(f,glm::vec3(0,1,0)));
            float speed=(cubeRow?8.f:2.5f)*dt;
            if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)camPos+=f*speed;
            if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)camPos-=f*speed;
            if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)camPos-=right*speed;
            if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)camPos+=right*speed;
            // 1-тапсырма: 10-аптадағы перне күйін сақтау әдісі.
            bool bNow=glfwGetKey(window,GLFW_KEY_B)==GLFW_PRESS;
            if(bNow&&!bWas)useBlinn=!useBlinn;
            bWas=bNow;
            // 2-тапсырма: көбейту арқылы 2..256.
            if(glfwGetKey(window,GLFW_KEY_RIGHT_BRACKET)==GLFW_PRESS)
                shininess=std::min(256.0f,shininess*(1.0f+1.5f*dt));
            if(glfwGetKey(window,GLFW_KEY_LEFT_BRACKET)==GLFW_PRESS)
                shininess=std::max(2.0f,shininess/(1.0f+1.5f*dt));
            if(lightMoving)lightTime+=dt;
        }
        int w,h;glfwGetFramebufferSize(window,&w,&h);if(w==0||h==0)continue;
        const MaterialPreset& mat=presets[materialPreset];
        const AttSet& att=attSets[attSet];
        char title[256];
        std::snprintf(title,sizeof(title),"Week 14 | %s | shininess %.1f | att d=%.0f (Kl %.3g, Kq %.3g) | spec map: %s | material: %s%s%s%s",
            useBlinn?"Blinn-Phong":"Phong",shininess,att.dist,att.Kl,att.Kq,
            specMode==0?"on":specMode==1?"off":"inverted",mat.name,
            colorLight?" | colour":"",twoLights?" | 2 lights":"",spotlight?" | spotlight":"");
        if(lastTitle!=title){glfwSetWindowTitle(window,title);lastTitle=title;}

        // 3-тапсырма: жарық көзі сахна бойынша жүреді.
        float t=lightTime;
        glm::vec3 lightPos(2.0f*sin(t*0.7f),1.0f+0.5f*sin(t*0.4f),2.0f*cos(t*0.7f));
        if(cubeRow)lightPos={1.f,.3f,-2.5f};          // 1- және 2-кубтың арасында
        if(fixedLightOn)lightPos=fixedLight;
        glm::vec3 lightPos2(-lightPos.x,.6f+.4f*cos(t*.9f),-lightPos.z);
        glm::vec3 color1(1.f),color2(0.f);
        if(colorLight){float ct=capturePath.empty()?float(now):t;
            color1=glm::vec3(.6f+.4f*sin(ct*1.3f),.6f+.4f*sin(ct*1.3f+2.1f),.6f+.4f*sin(ct*1.3f+4.2f));}
        if(twoLights){color1={1.f,.15f,.1f};color2={.15f,.35f,1.f};}
        glm::vec3 spotDirection=front();
        if(spotlight)lightPos=camPos;

        glViewport(0,0,w,h);glClearColor(.035f,.045f,.065f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glm::mat4 view=glm::lookAt(camPos,camPos+front(),glm::vec3(0,1,0));
        glm::mat4 projection=glm::perspective(glm::radians(fov),float(w)/h,.1f,120.f);

        glUseProgram(shader);
        // viewPos әр кадрда беріледі: камера қозғалғанда дақ бірге жүреді.
        glUniform3fv(glGetUniformLocation(shader,"viewPos"),1,glm::value_ptr(camPos));
        glUniform3f(glGetUniformLocation(shader,"material.ambient"),1.0f,1.0f,1.0f);
        glUniform3f(glGetUniformLocation(shader,"material.diffuse"),1.0f,1.0f,1.0f);
        glUniform3fv(glGetUniformLocation(shader,"material.specular"),1,glm::value_ptr(mat.specular));
        glUniform1f(glGetUniformLocation(shader,"material.shininess"),shininess);
        setLight(shader,"light",lightPos,color1,att);
        setLight(shader,"light2",lightPos2,color2,att);
        glUniform1i(glGetUniformLocation(shader,"useBlinn"),useBlinn);
        glUniform1i(glGetUniformLocation(shader,"useLight2"),twoLights);
        glUniform1i(glGetUniformLocation(shader,"specMode"),specMode);
        glUniform1i(glGetUniformLocation(shader,"spotOn"),spotlight);
        glUniform3fv(glGetUniformLocation(shader,"spotDir"),1,glm::value_ptr(spotDirection));
        glUniform1f(glGetUniformLocation(shader,"spotCut"),std::cos(glm::radians(12.5f)));
        glUniform1f(glGetUniformLocation(shader,"spotOuter"),std::cos(glm::radians(17.5f)));
        glUniformMatrix4fv(glGetUniformLocation(shader,"view"),1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shader,"projection"),1,GL_FALSE,glm::value_ptr(projection));
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,diffuseTex);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,specularTex);
        glBindVertexArray(vao);
        auto draw=[&](const glm::mat4& model,glm::vec2 uv){
            glm::mat3 normalMatrix=glm::transpose(glm::inverse(glm::mat3(model)));
            glUniformMatrix4fv(glGetUniformLocation(shader,"model"),1,GL_FALSE,glm::value_ptr(model));
            glUniformMatrix3fv(glGetUniformLocation(shader,"normalMatrix"),1,GL_FALSE,glm::value_ptr(normalMatrix));
            glUniform2fv(glGetUniformLocation(shader,"uvScale"),1,glm::value_ptr(uv));
            glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,nullptr);
        };
        // Еден: жалпақ бет Фонг/Блинн айырмасын жақсы көрсетеді.
        glm::mat4 floor=glm::translate(glm::mat4(1),glm::vec3(0,-.55f,-18.f));
        glUniform1i(glGetUniformLocation(shader,"plainFloor"),1);
        draw(glm::scale(floor,glm::vec3(14.f,.1f,50.f)),{1,1});
        glUniform1i(glGetUniformLocation(shader,"plainFloor"),0);
        if(cubeRow) for(int i=0;i<9;++i)          // z = 0, -5, ..., -40
            draw(glm::translate(glm::mat4(1),glm::vec3(0,0,-5.f*i)),{1,1});
        else draw(glm::mat4(1),{1,1});

        // Шам: бөлек қарапайым шейдер, сол VAO.
        glUseProgram(lampShader);
        glUniformMatrix4fv(glGetUniformLocation(lampShader,"view"),1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(lampShader,"projection"),1,GL_FALSE,glm::value_ptr(projection));
        glm::mat3 ident(1.f);glm::vec2 one(1.f);
        glUniformMatrix3fv(glGetUniformLocation(lampShader,"normalMatrix"),1,GL_FALSE,glm::value_ptr(ident));
        glUniform2fv(glGetUniformLocation(lampShader,"uvScale"),1,glm::value_ptr(one));
        auto lamp=[&](glm::vec3 p,glm::vec3 c){
            glm::mat4 lampModel=glm::translate(glm::mat4(1.0f),p);
            lampModel=glm::scale(lampModel,glm::vec3(0.12f));
            glUniformMatrix4fv(glGetUniformLocation(lampShader,"model"),1,GL_FALSE,glm::value_ptr(lampModel));
            glUniform3fv(glGetUniformLocation(lampShader,"lampColor"),1,glm::value_ptr(c));
            glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,nullptr);
        };
        if(!spotlight)lamp(lightPos,color1);
        if(twoLights)lamp(lightPos2,color2);

        if(!capturePath.empty()){capture(capturePath,w,h);break;}
        glfwSwapBuffers(window);
    }
    glDeleteBuffers(1,&ebo);glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);
    glDeleteTextures(1,&diffuseTex);glDeleteTextures(1,&specularTex);
    glDeleteProgram(shader);glDeleteProgram(lampShader);glfwDestroyWindow(window);glfwTerminate();
    return 0;
}
