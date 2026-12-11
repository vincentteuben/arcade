#include "launcher.h"
#include "games.h"

namespace {
using raith::Color;
constexpr Color red = 0xFF4040FFu;
constexpr Color yellow = 0xFFD800FFu;
constexpr Color green = 0x20D060FFu;
constexpr Color panel = 0x102B1CFFu;
constexpr Color muted = 0xA6B0ABFFu;
struct Rect {
    int x,y,w,h;
    bool contains(int px,int py) const {
        return px>=x && px<x+w && py>=y && py<y+h;
    }
};
constexpr Rect back{24,400,200,56};
struct Entry {
    const char* title;
    void (*draw)(raith::Game&);
    void (*reset)();
};
constexpr Entry games[] = {
    {"HELLO WORLD", hello_world, nullptr},
    {"PONG", pong, reset_pong},
    {"FROGGER", frogger, reset_frogger},
    {"PAC-MAN", pacman, reset_pacman},
    {"SPACE INVADERS", space_invaders, reset_space_invaders},
    {"PRISM", prism, reset_prism},
    {"BLOCKWORLD", blockworld, reset_blockworld},
    {"IRIE", irie, reset_irie},
    {"NINJA CHESS", ninja_chess, reset_ninja_chess},
    {"KNOTS", knots, reset_knots}
};
constexpr int game_count = sizeof(games)/sizeof(games[0]);
Rect tile(int index) {
    if(index==0) return {100,194,600,48};
    if(index>=5) return {100+(index-5)*121,390,116,62};
    return {100+((index-1)%2)*306,250+((index-1)/2)*60,294,52};
}

void centered(raith::Game& g, float baseline, const char* text, float size, Color color) {
    g.text((g.width()-g.text_width(text,size))/2,baseline,text,size,color);
}
void button(raith::Game& g, Rect r, const char* text, float size) {
    g.rect(r.x,r.y,r.w,r.h,green);
    g.rect(r.x+2,r.y+2,r.w-4,r.h-4,panel);
    while(size>12 && g.text_width(text,size)>r.w-24) size-=1;
    g.text(r.x+(r.w-g.text_width(text,size))/2,
           r.y+r.h/2+size/3,text,size,green);
}
void menu(raith::Game& g) {
    g.clear(raith::Black);
    centered(g,83,"RAITH",64,red);
    centered(g,145,"ARCADE",40,yellow);
    for(int i=0;i<5;++i) button(g,tile(i),games[i].title,26);
    g.rect(100,370,200,4,red);
    g.rect(300,370,200,4,yellow);
    g.rect(500,370,200,4,green);
    for(int i=5;i<game_count;++i) {
        const Rect p=tile(i);
        const Color accent=i==5?0x9CFFF5FFu:i==6?0xA9EF83FFu:i==7?0xFFD800FFu:i==8?0xFF9B64FFu:0xF5C78AFFu;
        g.rect(p.x,p.y,p.w,p.h,i==5?0x483A80FFu:0x476547FFu);
        for(int j=2;j<p.h-2;++j) {
            const unsigned k=unsigned(j*20/p.h);
            const Color shade=i==5?(((16+k)<<24)|((18+k)<<16)|((36+2*k)<<8)|255u):
                (((15+k)<<24)|((29+k)<<16)|((23+k)<<8)|255u);
            g.rect(p.x+2,p.y+j,p.w-4,1,shade);
        }
        g.rect(p.x+2,p.y+2,3,p.h-4,accent);
        float size=26;while(size>12&&g.text_width(games[i].title,size)>p.w-24)size-=1;
        g.text(p.x+(p.w-g.text_width(games[i].title,size))/2,p.y+29,games[i].title,size,accent);
        const char* sub=i==5?"LIGHT NETWORK":i==6?"VOXEL WORLD":i==7?"PIXEL SURF":i==8?"TIMO EDITION":"MARIELLE";
        g.text(p.x+(p.w-g.text_width(sub,13))/2,p.y+49,sub,13,0xE2E9FFFFu);
    }
}
}

void arcade::Launcher::frame(raith::Game& g) {
    Touch::Contact contacts[10];
    const auto n = g.touch().get(contacts,10);
    if(n && !held_) {
        const auto& p = contacts[0];
        if(selected_>=0) {
            if(back.contains(p.x,p.y)) selected_=-1;
        } else {
            for(int i=0;i<game_count;++i)
                if(tile(i).contains(p.x,p.y)) { selected_=i; if(games[i].reset) games[i].reset(); break; }
        }
    }
    held_ = n!=0;
    if(selected_>=0) {
        games[selected_].draw(g);
        if(games[selected_].draw!=irie) button(g,back,"BACK",24); // IRIE draws its own bitmap Back
    } else {
        menu(g);
    }
}

void frame(raith::Game& game) {
    static arcade::Launcher launcher;
    launcher.frame(game);
}
