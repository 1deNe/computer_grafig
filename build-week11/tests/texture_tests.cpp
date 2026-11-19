#define main week11_application_main
#include "../main.cpp"
#undef main

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
int main() {
    try {
        for (int fps : {30,144}) {
            uvScale=1;
            resetCamera();
            for(int i=0;i<fps;++i) {
                changeUV(1.f/fps,false,true);
                moveCamera(1.f/fps,true,false,false,false,false,false,false);
            }
            require(std::abs(uvScale-3)<.0001f,"UV speed depends on FPS");
            require(glm::length(camPos-glm::vec3(0,0,1.5f))<.0002f,"Camera speed regression");
        }
        changeUV(100,false,true); require(uvScale==8,"UV upper bound");
        changeUV(100,true,false); require(uvScale==.5f,"UV lower bound");
        changeUV(1,true,true); require(uvScale==.5f,"Opposite keys");
        wrapMode=0;
        onKey(nullptr,GLFW_KEY_F3,0,GLFW_REPEAT,0);
        require(wrapMode==0,"Key repeat toggled wrap");
        for(int i=0;i<4;++i) onKey(nullptr,GLFW_KEY_F3,0,GLFW_PRESS,0);
        require(wrapMode==0,"Wrap cycle");
        require(sizeof(vertices)/sizeof(float)==24*5,"Vertex stride");
        for(auto index:indices) require(index<24,"Index out of range");
        for(int f=0;f<6;++f) {
            require(vertices[f*20+3]==0 && vertices[f*20+4]==0,"Face UV origin");
            require(vertices[f*20+13]==1 && vertices[f*20+14]==1,"Face UV extent");
        }
        resetCamera(); mouse_callback(nullptr,100,100); mouse_callback(nullptr,200,0);
        require(std::abs(yaw+87)<.0001f && std::abs(pitch-3)<.0001f,"Mouse regression");
        scroll_callback(nullptr,0,1000); require(fov==1,"FOV min");
        scroll_callback(nullptr,0,-1000); require(fov==90,"FOV max");
        std::cout << "PASS: UV bounds/FPS, wrap, mesh, camera, mouse and FOV\n";
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
