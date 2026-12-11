// The same launcher and game sources used by the native targets.
#include "raith_game.h"
namespace {
constexpr int W=800,H=480;
uint8_t bytes[W*H*2];
struct Application {
    Framebuffer display{W,H,bytes};
    Contacts touch;
    raith::Game game{display,touch};
};
Application& app(){static Application instance;return instance;}
}
extern "C" {
int arcade_width(){return W;}
int arcade_height(){return H;}
const void* arcade_pixels(){return bytes;}
int arcade_init(){app();return 0;}
int arcade_frame(){frame(app().game);return 0;}
void arcade_pointer(uint32_t id,int x,int y,int down){app().touch.update(id,x,y,down!=0);}
void arcade_reset(){app().touch.reset();}
}
