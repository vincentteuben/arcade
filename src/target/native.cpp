// Native ATUM -> RAITH kernel -> Arcade. No application graphics in the host.
#include "raith_game.h"
#include "raith_kernel.h"
#ifdef ATUM_BURNER_WINDOWS
#include "target/windows/adapter.h"
using Adapter = WindowsBootloader;
#else
#include "target/posix/bootloader.h"
using Adapter = PosixBootloader;
#endif
#ifdef ARCADE_SDL
#include <SDL3/SDL.h>
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

namespace {
constexpr int W=800,H=480,N=W*H;
struct App {
    std::vector<uint8_t> source=std::vector<uint8_t>(N*2), pixels=std::vector<uint8_t>(N*2);
    std::vector<uint16_t> artwork=std::vector<uint16_t>(N);
    Framebuffer display{W,H,source.data()};
    Contacts touch;
    raith::Game game{display,touch};
    unsigned frames=0,limit=0;
#ifndef ARCADE_SDL
    uint64_t menu=0,hello=0;
#else
    SDL_Window* window=nullptr;
    SDL_Renderer* renderer=nullptr;
    SDL_Texture* texture=nullptr;
    bool sdl=false;
    bool init(){
        if(!SDL_Init(SDL_INIT_VIDEO))return false;
        sdl=true;
        window=SDL_CreateWindow("RAITH Arcade",W,H,0);
        renderer=window?SDL_CreateRenderer(window,nullptr):nullptr;
        texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,W,H):nullptr;
        if(!texture)return false;
        SDL_SetRenderVSync(renderer,1);
        return true;
    }
    ~App(){
        if(texture)SDL_DestroyTexture(texture);
        if(renderer)SDL_DestroyRenderer(renderer);
        if(window)SDL_DestroyWindow(window);
        if(sdl)SDL_Quit();
    }
#endif
};
int32_t render(void* user,uint16_t* dst,uint32_t w,uint32_t h){
    auto& a=*static_cast<App*>(user);
    if(w!=W||h!=H)return -1;
#ifndef ARCADE_SDL
    if(a.frames==6)return 0;
    switch(a.frames){
        case 1:a.touch.update(0,400,230,true);break;
        case 2:a.touch.update(0,100,420,true);break;
        case 3:a.touch.update(0,100,420,false);break;
        case 4:a.touch.update(0,100,420,true);break;
        case 5:a.touch.update(0,100,420,false);break;
    }
#else
    if(!a.sdl&&!a.init()){std::fprintf(stderr,"SDL init: %s\n",SDL_GetError());return -2;}
    if(a.limit&&a.frames>=a.limit)return 0;
    SDL_Event e;
    while(SDL_PollEvent(&e)){
        if(e.type==SDL_EVENT_QUIT||(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_ESCAPE))return 0;
        if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST)a.touch.reset();
        if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)
            if(e.button.which!=SDL_TOUCH_MOUSEID&&e.button.button==SDL_BUTTON_LEFT)
                a.touch.update(0,int(e.button.x),int(e.button.y),e.type==SDL_EVENT_MOUSE_BUTTON_DOWN);
        if(e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which!=SDL_TOUCH_MOUSEID&&(e.motion.state&SDL_BUTTON_LMASK))
            a.touch.update(0,int(e.motion.x),int(e.motion.y),true);
        if(e.type==SDL_EVENT_FINGER_DOWN||e.type==SDL_EVENT_FINGER_MOTION||e.type==SDL_EVENT_FINGER_UP)
            a.touch.update(uint32_t(e.tfinger.fingerID)+1,int(e.tfinger.x*W),int(e.tfinger.y*H),e.type!=SDL_EVENT_FINGER_UP);
    }
#endif
    frame(a.game);
    for(int i=0;i<N;++i)dst[i]=uint16_t(a.source[2*i])<<8|a.source[2*i+1];
    return 1;
}
int32_t present(void* user,const uint8_t* src,uint32_t w,uint32_t h){
    auto& a=*static_cast<App*>(user);
    if(w!=W||h!=H||std::memcmp(src,a.source.data(),N*2)!=0)return -1;
#ifndef ARCADE_SDL
    uint64_t hash=14695981039346656037ull;
    for(int i=0;i<N*2;++i)hash=(hash^src[i])*1099511628211ull;
    if(a.frames==0){a.menu=hash;if(!a.display.get_pixel(100,194))return -2;}
    else if(a.frames==1){
        a.hello=hash;
        unsigned white=0;
        for(int y=180;y<280;++y)for(int x=90;x<700;++x)
            if(a.display.get_pixel(x,y)==0xffff)++white;
        if(hash==a.menu||white<=100||!a.display.get_pixel(24,400))return -3;
    }else if(a.frames<=3){if(hash!=a.hello)return -4;}
    else if(hash!=a.menu)return -5;
    std::printf("ATUM -> RAITH -> Arcade frame %u PASS | %016llx\n",a.frames,
                static_cast<unsigned long long>(hash));
#else
    if(!SDL_UpdateTexture(a.texture,nullptr,a.artwork.data(),W*2)||
       !SDL_RenderClear(a.renderer)||!SDL_RenderTexture(a.renderer,a.texture,nullptr,nullptr)||
       !SDL_RenderPresent(a.renderer))return -6;
#endif
    ++a.frames;return 0;
}
}
int main(int argc,char** argv){
    const auto dir=std::filesystem::path(argv[0]).parent_path();
    const auto image_path=(dir/"raith.img").string();
    const auto store_path=(dir/"arcade.nv").string();
    App app;
    if(argc==3&&std::strcmp(argv[1],"--frames")==0){
        app.limit=std::strtoul(argv[2],nullptr,10);if(!app.limit)return 1;
    }else if(argc!=1)return 1;
    std::ifstream input(image_path,std::ios::binary);
    std::vector<uint8_t> image((std::istreambuf_iterator<char>(input)),{});
    if(image.size()<=20){std::fprintf(stderr,"Missing or invalid %s\n",image_path.c_str());return 2;}
    RaithKernelContext ctx{1,W,H,app.pixels.data(),N*2,app.artwork.data(),N,&app,render,present};
    Adapter loader(store_path.c_str(),&ctx);
    if(image.size()>loader.capacity())return 3;
    for(uint32_t i=0;i<image.size();++i){
        uint8_t old;
        if(!loader.read(i,&old)||(old!=image[i]&&!loader.write(i,image[i])))return 4;
    }
    int32_t result=-99;
    if(!loader.boot(0,&result)||result!=0){std::fprintf(stderr,"ATUM/RAITH FAIL: %d\n",result);return 5;}
#ifndef ARCADE_SDL
    if(app.frames!=6)return 6;
#endif
    if(!app.frames)return 7;
    std::printf("ATUM -> RAITH -> Arcade PASS | %u frames\n",app.frames);
    return 0;
}
