// Exercise the actual application's controls and shared camera implementation.
#define main week12_application_main
#include "../main.cpp"
#undef main

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
int main() {
    try {
        for (int fps : {30,144}) {
            blend=.25f;
            resetCamera();
            for (int i=0;i<fps;++i) {
                changeBlend(1.f/fps,false,true);
                moveCamera(1.f/fps,true,false,false,false,false,false,false);
            }
            require(std::abs(blend-.75f)<.0001f,"Blend depends on FPS");
            require(glm::length(camPos-glm::vec3(0,0,1.5f))<.0002f,"Camera regression");
        }
        changeBlend(100,false,true); require(blend==1,"Upper blend bound");
        changeBlend(100,true,false); require(blend==0,"Lower blend bound");
        blend=.4f; changeBlend(1,true,true); require(blend==.4f,"Opposite arrows");
        changeBlend(0,false,true); require(blend==.4f,"Zero dt");
        autoBlend=false;
        onKey(nullptr,GLFW_KEY_B,0,GLFW_REPEAT,0);
        require(!autoBlend,"Repeat toggled auto blend");
        onKey(nullptr,GLFW_KEY_B,0,GLFW_PRESS,0);
        require(autoBlend,"B did not enable animation");
        require(std::abs(animatedBlend(0)-.5f)<.0001f,"Auto midpoint");
        require(std::abs(animatedBlend(glm::half_pi<float>())-1)<.0001f,"Auto maximum");
        for (int i=-1000;i<=1000;++i)
            require(animatedBlend(i*.1f)>=0 && animatedBlend(i*.1f)<=1,"Auto outside bounds");
        blendMode=Mix;
        for(int i=0;i<ModeCount;++i) onKey(nullptr,GLFW_KEY_F3,0,GLFW_PRESS,0);
        require(blendMode==Mix,"Mode cycle");
        onKey(nullptr,GLFW_KEY_F8,0,GLFW_PRESS,0);
        require(brokenUnits && !wrongId,"Broken unit switch");
        onKey(nullptr,GLFW_KEY_F9,0,GLFW_PRESS,0);
        require(wrongId && !brokenUnits,"Wrong ID switch");
        onKey(nullptr,GLFW_KEY_R,0,GLFW_PRESS,0);
        require(!wrongId && !brokenUnits && !autoBlend && !perFace && blend==.5f && blendMode==Mix,"Reset experiments");
        onKey(nullptr,GLFW_KEY_F4,0,GLFW_PRESS,0); require(blendMode==Decal,"Decal shortcut");
        onKey(nullptr,GLFW_KEY_F5,0,GLFW_PRESS,0); require(blendMode==Gradient,"Gradient shortcut");
        onKey(nullptr,GLFW_KEY_F6,0,GLFW_PRESS,0); require(blendMode==Smooth,"Smooth shortcut");
        onKey(nullptr,GLFW_KEY_F7,0,GLFW_PRESS,0); require(blendMode==Triple,"Triple shortcut");
        require(sizeof(vertices)/sizeof(float)==24*5,"Mesh stride");
        require(sizeof(indices)/sizeof(unsigned int)==36,"Six indexed faces");
        for(auto index:indices) require(index<24,"Index bounds");
        resetCamera(); mouse_callback(nullptr,100,100); mouse_callback(nullptr,200,0);
        require(std::abs(yaw+87)<.0001f && std::abs(pitch-3)<.0001f,"Mouse regression");
        scroll_callback(nullptr,0,1000); require(fov==1,"Minimum FOV");
        scroll_callback(nullptr,0,-1000); require(fov==90,"Maximum FOV");
        for(const auto& name:{"container.png","pattern.png","logo.png"}) {
            int w=0,h=0,n=0;
            auto path=std::string(ASSET_DIR)+"/"+name;
            auto data=stbi_load(path.c_str(),&w,&h,&n,0);
            require(data!=nullptr,"Missing image");
            require(w==512 && h==512,"Image dimensions");
            require(n==(std::string(name)=="logo.png" ? 4 : 3),"Image channels");
            if(n==4) {
                int clear=0,partial=0,opaque=0;
                for(int i=0;i<w*h;++i) {
                    auto alpha=data[i*4+3];
                    if(alpha==0) ++clear; else if(alpha==255) ++opaque; else ++partial;
                }
                require(clear>0 && partial>0 && opaque>0,"All three alpha cases required");
            }
            stbi_image_free(data);
        }
        std::cout << "PASS: blend bounds/FPS, modes, animation, reset, camera, RGB/RGBA assets\n";
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
