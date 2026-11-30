#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <utility>
#include <stdexcept>
#include <string>
#include <vector>

static glm::vec3 camera(2.2f, 1.5f, 4.8f);
static float yaw=-115.f, pitch=-15.f, fov=45.f, ambient=.1f;
static bool firstMouse=true, dragging=false, orbit=true, wrongNormal=false, noMax=false, gouraud=false, stretched=false;
static double lastX=0,lastY=0;
static int cubeCount=1;
static glm::vec3 front() {
    return glm::normalize(glm::vec3(cos(glm::radians(yaw))*cos(glm::radians(pitch)),
        sin(glm::radians(pitch)),sin(glm::radians(yaw))*cos(glm::radians(pitch))));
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
    if (key==GLFW_KEY_1) {orbit=false;wrongNormal=noMax=gouraud=stretched=false;ambient=.1f;}
    if (key==GLFW_KEY_2) orbit=!orbit;
    if (key==GLFW_KEY_3) {noMax=!noMax;ambient=noMax?.4f:.1f;}
    if (key==GLFW_KEY_4) {stretched=true;wrongNormal=!wrongNormal;}
    if (key==GLFW_KEY_5) gouraud=!gouraud;
    if (key==GLFW_KEY_6) cubeCount=cubeCount==1?5:1;
    if (key==GLFW_KEY_R) {camera={2.2f,1.5f,4.8f};yaw=-115;pitch=-15;ambient=.1f;
        orbit=true;wrongNormal=noMax=gouraud=stretched=false;cubeCount=1;}
}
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
out vec2 UV; out vec3 FragPos; out vec3 Normal; out vec3 LightResult;
uniform mat4 model,view,projection;
uniform mat3 normalMatrix;
uniform vec3 lightPos,lightColor;
uniform float ambientStrength;
uniform int wrongNormal,noMax;
void main() {
    FragPos=vec3(model*vec4(aPos,1.0));
    Normal=(wrongNormal==1?mat3(model):normalMatrix)*aNormal;
    UV=aUV;
    vec3 n=normalize(Normal);
    vec3 l=normalize(lightPos-FragPos);
    float d=dot(n,l);
    LightResult=(ambientStrength+(noMax==1?d:max(d,0.0)))*lightColor;
    gl_Position=projection*view*vec4(FragPos,1.0);
})";
static const char* fragmentShader=R"(
#version 330 core
in vec2 UV; in vec3 FragPos; in vec3 Normal; in vec3 LightResult;
out vec4 FragColor;
uniform sampler2D ourTexture;
uniform vec3 lightPos,lightColor;
uniform float ambientStrength;
uniform int noMax,gouraud;
void main() {
    vec3 norm=normalize(Normal);
    vec3 lightDir=normalize(lightPos-FragPos);
    float d=dot(norm,lightDir);
    vec3 ambient=ambientStrength*lightColor;
    vec3 diffuse=(noMax==1?d:max(d,0.0))*lightColor;
    vec3 result=gouraud==1?LightResult:ambient+diffuse;
    vec4 texel=texture(ourTexture,UV);
    FragColor=vec4(result*texel.rgb,texel.a);
})";
// 24 separate vertices permit one outward normal per cube face.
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
static void capture(const std::string& path,int w,int h) {
    std::vector<unsigned char> data(size_t(w)*h*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,data.data());
    std::ofstream f(std::filesystem::u8path(path),std::ios::binary);
    if (!f) throw std::runtime_error("Cannot create screenshot");
    f<<"P6\n"<<w<<" "<<h<<"\n255\n";
    for(int y=h-1;y>=0;--y) f.write((char*)data.data()+size_t(y)*w*3,w*3);
}
int main(int argc,char** argv) {
    std::string preset,capturePath;float fixedTime=-1;
    for(int i=1;i<argc;++i) {
        std::string a=argv[i];
        if(a=="--preset"&&i+1<argc)preset=argv[++i];
        else if(a=="--capture"&&i+1<argc)capturePath=argv[++i];
        else if(a=="--time"&&i+1<argc)fixedTime=std::stof(argv[++i]);
        else {std::cerr<<"Usage: cg [--preset basic|moving|no-max|wrong-normal|right-normal|ambient-0|ambient-05|gouraud|phong] [--capture file.ppm] [--time seconds]\n";return 1;}
    }
    if(preset=="basic")orbit=false;
    else if(preset=="moving")orbit=true;
    else if(preset=="no-max"){orbit=false;noMax=true;ambient=.4f;
        camera={2.f,1.f,-4.f};yaw=116.565f;pitch=-12.6f;}
    else if(preset=="wrong-normal"){orbit=false;stretched=wrongNormal=true;}
    else if(preset=="right-normal"){orbit=false;stretched=true;}
    else if(preset=="ambient-0"){orbit=false;ambient=0;}
    else if(preset=="ambient-05"){orbit=false;ambient=.5f;}
    else if(preset=="gouraud"){orbit=false;gouraud=true;}
    else if(preset=="phong"){orbit=false;}
    else if(!preset.empty()){std::cerr<<"Unknown preset\n";return 1;}
    if(!glfwInit())return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window=glfwCreateWindow(1280,720,"Week 13 | Lambert lighting",nullptr,nullptr);
    if(!window){glfwTerminate();return 1;}
    glfwMakeContextCurrent(window);
    if(!gladLoadGL((GLADloadfunc)glfwGetProcAddress)){glfwTerminate();return 1;}
    glfwSwapInterval(1);glEnable(GL_DEPTH_TEST);
    glfwSetKeyCallback(window,keys);
    glfwSetCursorPosCallback(window,mouse);
    glfwSetMouseButtonCallback(window,[](GLFWwindow*,int button,int action,int){
        if(button==GLFW_MOUSE_BUTTON_RIGHT){dragging=action==GLFW_PRESS;firstMouse=true;}});
    glfwSetScrollCallback(window,[](GLFWwindow*,double,double dy){fov=std::clamp(fov-float(dy),20.f,80.f);});
    unsigned int shader;
    try {shader=program(vertexShader,fragmentShader);}
    catch(const std::exception& e){std::cerr<<e.what()<<"\n";glfwTerminate();return 1;}
    int tw,th,n;stbi_set_flip_vertically_on_load(1);
    unsigned char* pixels=stbi_load(ASSET_DIR "/container.png",&tw,&th,&n,0);
    if(!pixels){std::cerr<<"Texture missing\n";glfwTerminate();return 1;}
    unsigned int texture;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,n==4?GL_RGBA:GL_RGB,tw,th,0,n==4?GL_RGBA:GL_RGB,GL_UNSIGNED_BYTE,pixels);
    glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(pixels);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    unsigned int vao,vbo,ebo;glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glGenBuffers(1,&ebo);
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(indices),indices,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(5*sizeof(float)));glEnableVertexAttribArray(2);
    glUseProgram(shader);glUniform1i(glGetUniformLocation(shader,"ourTexture"),0);
    double previous=glfwGetTime();
    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();double now=glfwGetTime();float dt=std::min(float(now-previous),.05f);previous=now;
        if(capturePath.empty()){
            glm::vec3 f=front(),right=glm::normalize(glm::cross(f,glm::vec3(0,1,0)));
            if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)camera+=f*dt*2.5f;
            if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)camera-=f*dt*2.5f;
            if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)camera-=right*dt*2.5f;
            if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)camera+=right*dt*2.5f;
            if(glfwGetKey(window,GLFW_KEY_O)==GLFW_PRESS)ambient=std::min(.5f,ambient+.3f*dt);
            if(glfwGetKey(window,GLFW_KEY_L)==GLFW_PRESS)ambient=std::max(0.f,ambient-.3f*dt);
        }
        int w,h;glfwGetFramebufferSize(window,&w,&h);if(w==0||h==0)continue;
        float t=fixedTime>=0?fixedTime:float(now);
        glm::vec3 light=orbit?glm::vec3(1.5f*sin(t),1.f,1.5f*cos(t)):glm::vec3(0.f,0.f,1.2f);
        if(stretched)light={1.2f,1.f,2.f};
        glViewport(0,0,w,h);glClearColor(.065f,.085f,.12f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glUseProgram(shader);
        glUniform3fv(glGetUniformLocation(shader,"lightPos"),1,glm::value_ptr(light));
        glUniform3f(glGetUniformLocation(shader,"lightColor"),1,1,1);
        glUniform1f(glGetUniformLocation(shader,"ambientStrength"),ambient);
        glUniform1i(glGetUniformLocation(shader,"wrongNormal"),wrongNormal);
        glUniform1i(glGetUniformLocation(shader,"noMax"),noMax);
        glUniform1i(glGetUniformLocation(shader,"gouraud"),gouraud);
        glm::mat4 view=glm::lookAt(camera,camera+front(),glm::vec3(0,1,0));
        glm::mat4 projection=glm::perspective(glm::radians(fov),float(w)/h,.1f,100.f);
        glUniformMatrix4fv(glGetUniformLocation(shader,"view"),1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shader,"projection"),1,GL_FALSE,glm::value_ptr(projection));
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);glBindVertexArray(vao);
        for(int i=0;i<cubeCount;++i){
            glm::mat4 model=glm::translate(glm::mat4(1),glm::vec3((i%3-1)*1.5f,0,-(i/3)*1.8f));
            if(cubeCount==1)model=glm::mat4(1);
            if(i==0&&stretched){model=glm::scale(model,glm::vec3(1,2.5f,1));model=glm::rotate(model,glm::radians(45.f),glm::vec3(0,0,1));}
            glm::mat3 normalMatrix=glm::transpose(glm::inverse(glm::mat3(model)));
            glUniformMatrix4fv(glGetUniformLocation(shader,"model"),1,GL_FALSE,glm::value_ptr(model));
            glUniformMatrix3fv(glGetUniformLocation(shader,"normalMatrix"),1,GL_FALSE,glm::value_ptr(normalMatrix));
            glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,nullptr);
        }
        if(!capturePath.empty()){capture(capturePath,w,h);break;}
        glfwSwapBuffers(window);
    }
    glDeleteBuffers(1,&ebo);glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);
    glDeleteTextures(1,&texture);glDeleteProgram(shader);glfwDestroyWindow(window);glfwTerminate();
    return 0;
}
