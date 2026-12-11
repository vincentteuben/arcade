// Deliberately isolated from PocketOS Display and the KEHMRA bridge.
// Compile the pinned upstream rasterizer, with distinct C++ symbols so it
// cannot collide with any other engine translation unit.
#define Display IrieRastaDisplay
#define Rasta IrieRasta
#include <rasta.h>
#include <system_font.h>
#include <../src/rasta.cpp>
#undef Rasta
#undef Display
#include "irie_pixels.h"

namespace irie_pixel {
namespace {
using C=uint32_t;
constexpr int W=200,H=120;
constexpr C ink=0x100F26FFu, red=0xF44848FFu, gold=0xFFCE49FFu,
    green=0x55E76AFFu, darkgreen=0x167A48FFu, cream=0xFFF0B4FFu,
    teal=0x0C6E78FFu, aqua=0x45DCC3FFu, ocean=0x12475EFFu;
int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
int absval(int x){return x<0?-x:x;}

// Opaque, aliased primitives and the 1bpp font never read destination
// pixels. Forward every span directly to RAITH, without a shadow buffer.
class Surface final: public IrieRastaDisplay {
    Target t_;
public:
    explicit Surface(Target t):IrieRastaDisplay(W,H,PixelFormat::RGBA8888),t_(t){}
    void set_pixel(int x,int y,uint32_t c) override {fill_rect(x,y,1,1,c);}
    uint32_t get_pixel(int,int) const override {return 0;}
    const void* pixels() const override {return nullptr;}
    void fill_span(int x,int y,int w,uint32_t c) override {fill_rect(x,y,w,1,c);}
    void fill_rect(int x,int y,int w,int h,uint32_t c) override {
        if(w<=0||h<=0)return;
        int a=clamp(x,0,W),b=clamp(x+w,0,W),u=clamp(y,0,H),v=clamp(y+h,0,H);
        if(b>a&&v>u)t_.rect(t_.user,a,u,b-a,v-u,c);
    }
    void clear(uint32_t c) override {fill_rect(0,0,W,H,c);}
};
struct Drop {int x=0,y=0,kind=0;bool live=false;};
struct Spark {int x=0,y=0,dx=0,dy=0,life=0;C c=0;};
struct State {
    unsigned tick=0,rng=0x1337cafeu;
    int x=100,target=100,score=0,combo=0,best=0,lives=3,flash=0,spawn=0;
    bool armed=false,held=false,started=false;
    Drop drops[14]{};
    Spark sparks[40]{};
} s;
unsigned random(){s.rng^=s.rng<<13;s.rng^=s.rng>>17;s.rng^=s.rng<<5;return s.rng;}
int level(){return 1+clamp(s.score/180,0,9);}
void burst(int x,int y,C c){
    int n=0;
    for(auto& p:s.sparks)if(!p.life){
        p={x,y,int(random()%7)-3,-int(random()%4)-1,12+int(random()%10),c};
        if(++n==9)break;
    }
}
void spawn(){
    for(auto& d:s.drops)if(!d.live){
        d={12+int(random()%176),21*4,(random()%4==0)?1:0,true};break;
    }
}
void update(int x,int y){
    bool down=x>=0&&y>=0;
    if(!down)s.armed=true;
    if(!s.armed)return;
    const bool fresh=down&&!s.held;
    s.held=down;
    if(!s.lives){
        if(fresh&&x>=64&&x<136&&y>=65&&y<79){s=State{};s.armed=true;s.held=true;}
        return;
    }
    if(!s.started){
        if(fresh&&y>=18&&y<98){s.started=true;s.target=clamp(x,12,187);}
        else if(fresh&&y>=100&&y<114&&x>=62){s.started=true;}
        else return;
    }
    if(down&&y>=18&&y<98)s.target=clamp(x,12,187);
    if(down&&y>=100&&y<114){
        if(x>=62&&x<120)s.target=clamp(s.x-7,12,187);
        if(x>=122&&x<194)s.target=clamp(s.x+7,12,187);
    }
    s.x+=clamp(s.target-s.x,-4,4);
    if(s.flash>0)--s.flash;
    if(++s.spawn>=clamp(34-level()*2,14,32)){s.spawn=0;spawn();}
    for(auto& d:s.drops)if(d.live){
        d.y+=2+level();
        int y=d.y/4;
        if(y>=82&&y<=92&&absval(d.x-s.x)<=11){
            d.live=false;
            if(d.kind){
                if(!s.flash){--s.lives;s.combo=0;s.flash=45;burst(d.x,y,red);}
            }else{
                ++s.combo;if(s.combo>s.best)s.best=s.combo;
                s.score+=10+clamp(s.combo-1,0,10)*2;
                burst(d.x,y,gold);
            }
        }else if(y>96){
            d.live=false;if(!d.kind)s.combo=0;
        }
    }
    for(auto& p:s.sparks)if(p.life){--p.life;p.x+=p.dx;p.y+=p.dy;if(p.life%5==0)++p.dy;}
}
void txt(IrieRasta& r,int x,int y,const char* text,C c=cream,int scale=1){
    r.text(x,y,text,c,font_system,scale);
}
void center(IrieRasta& r,int x,int y,const char* text,C c=cream,int scale=1){
    txt(r,x-r.text_width(text,font_system,scale)/2,y,text,c,scale);
}
void number(IrieRasta& r,int x,int y,int value,C c=cream){
    char buf[12];int i=11;buf[i]=0;unsigned v=unsigned(value);
    do{buf[--i]=char('0'+v%10);v/=10;}while(v&&i);
    txt(r,x,y,buf+i,c);
}
void leaf(IrieRasta& r,int x,int y,int k=1){
    // Symmetric serrated seven-lobed pixel emblem, with a bright vein.
    static const char* sprite[]={
        "......g......","......g......","...g..g..g...",
        "...gg.g.gg...","g...ggggg...g","gg..ggggg..gg",
        ".gg.ggggg.gg.",".ggggggggggg.","...ggggggg...",
        "ggggggggggggg","..ggggggggg..",".....ggg.....",
        "......g......","......g......"};
    for(int j=0;j<14;++j)for(int i=0;i<13;++i)if(sprite[j][i]=='g')
        r.fill_rect(x+(i-6)*k,y+(j-7)*k,k,k,(i==6||j==9)?green:darkgreen);
}
void palm(IrieRasta& r,int x,int y,int dir,C c){
    for(int j=0;j<24;++j)r.fill_rect(x+dir*(j*j/140),y-j,3,1,c);
    int a=x+dir*4,b=y-23;
    r.fill_triangle(a,b,a-18,b+4,a-13,b-3,c);
    r.fill_triangle(a,b,a+18,b+4,a+13,b-3,c);
    r.fill_triangle(a,b,a-10,b-11,a-2,b-2,c);
    r.fill_triangle(a,b,a+10,b-11,a+2,b-2,c);
    r.fill_triangle(a,b,a-14,b+12,a-9,b,c);
    r.fill_triangle(a,b,a+14,b+12,a+9,b,c);
}
void scene(IrieRasta& r){
    r.clear(ink);
    constexpr C sky[]={0x34234EFFu,0x56345EFFu,0x88405FFFu,0xBF5960FFu,0xF37A58FFu,0xFFAA63FFu};
    for(int i=0;i<6;++i)r.fill_rect(0,17+i*7,W,7,sky[i]);
    r.fill_circle(100,47,19,gold);
    for(int j=42;j<66;j+=4)r.fill_rect(81,j,39,1,0xF98E59FFu);
    r.fill_triangle(0,61,36,36,79,61,0x433B60FFu);
    r.fill_triangle(200,62,165,33,117,62,0x433B60FFu);
    r.fill_triangle(0,62,22,47,65,62,0x244D58FFu);
    r.fill_triangle(200,62,179,46,141,62,0x244D58FFu);
    r.fill_rect(0,58,W,40,ocean);
    for(int j=0;j<8;++j){
        int y=59+j*5;
        r.fill_rect(0,y,W,1,j%2?teal:0x25647AFFu);
        for(int i=0;i<6;++i){
            int x=int((unsigned(i*43+j*17)+s.tick/unsigned(5-j/2))%220)-10;
            r.fill_rect(x,y+2,5+j*2,1,j>3?aqua:teal);
        }
    }
    for(int j=0;j<7;++j){
        int w=7+j*3;
        r.fill_rect(100-w/2+int((s.tick/6+j)%3)-1,61+j*3,w,1,0xD3A85BFFu);
    }
    r.fill_triangle(0,58,0,78,33,61,ink);
    r.fill_triangle(199,58,199,78,169,61,ink);
    palm(r,10,65,1,ink);palm(r,188,65,-1,ink);
    for(int i=0;i<13;++i){
        int x=(i*37+int(s.tick/9))%200;
        r.set_pixel(x,23+(i*11)%14,cream);
    }
}
void player(IrieRasta& r){
    int x=s.x,y=86;
    // Wide, striped surfboard and tiny animated pixel surfer.
    r.fill_rect(x-12,y+5,25,2,ink);
    r.fill_rect(x-10,y+4,21,2,gold);
    r.fill_rect(x-9,y+4,6,2,red);r.fill_rect(x+4,y+4,6,2,green);
    r.fill_rect(x-14,y+7,6,1,aqua);r.fill_rect(x+9,y+8,7,1,aqua);
    if(s.flash&&s.flash%8<4)return;
    r.fill_rect(x-3,y-9,7,5,ink);
    r.fill_rect(x-2,y-8,5,4,0xA86A39FFu);
    r.fill_rect(x-4,y-10,9,2,green);
    r.fill_rect(x-3,y-11,7,1,gold);
    r.fill_rect(x-3,y-3,7,5,red);
    r.fill_rect(x-4,y-2,9,1,gold);
    r.fill_rect(x-5,y-3,2,1,0xA86A39FFu);
    r.fill_rect(x+4,y-5,3,2,0xA86A39FFu);
    r.fill_rect(x-3,y+2,2,2,ink);r.fill_rect(x+2,y+2,2,2,ink);
}
void button(IrieRasta& r,int x,int w,const char* label,bool pressed,C c){
    r.fill_rect(x,100,w,14,c);
    r.fill_rect(x+1,101,w-2,12,pressed?0x376D53FFu:ink);
    center(r,x+w/2,103,label,c);
}
void draw(IrieRasta& r,int tx,int ty){
    scene(r);
    for(auto& d:s.drops)if(d.live){
        int y=d.y/4;
        if(d.kind){
            r.fill_circle(d.x,y,4,ink);r.fill_circle(d.x,y,3,0x9A532EFFu);
            r.set_pixel(d.x-1,y-1,gold);r.set_pixel(d.x+1,y-1,ink);
            r.set_pixel(d.x,y+1,ink);
        }else leaf(r,d.x,y);
    }
    for(auto& p:s.sparks)if(p.life)r.fill_rect(p.x,p.y,p.life>9?2:1,1,p.c);
    player(r);
    r.fill_rect(0,0,W,17,ink);
    r.fill_rect(0,15,67,2,red);r.fill_rect(67,15,66,2,gold);r.fill_rect(133,15,67,2,green);
    txt(r,5,3,"IRIE",gold,1);txt(r,28,3,"SCORE",cream);number(r,56,3,s.score,gold);
    txt(r,86,3,"X",green);number(r,92,3,s.combo,green);
    txt(r,113,3,"LV",cream);number(r,127,3,level(),cream);
    for(int i=0;i<3;++i){
        r.fill_rect(157+i*13,4,9,7,i<s.lives?red:0x3A334AFFu);
        r.fill_rect(158+i*13,3,3,2,i<s.lives?red:0x3A334AFFu);
        r.fill_rect(162+i*13,3,3,2,i<s.lives?red:0x3A334AFFu);
    }
    if(!s.started||!s.lives){
        r.fill_rect(28,27,144,55,ink);r.rect(28,27,144,55,gold);
        if(!s.started){
            center(r,100,31,"IRIE",red,2);
            center(r,100,49,"ONE PIXEL ONE LOVE",gold);
            center(r,100,61,"CATCH LEAVES / DODGE NUTS",green);
            center(r,100,72,"TOUCH TO SURF",cream);
        }else{
            center(r,100,31,"WIPEOUT!",red,2);
            txt(r,48,50,"SCORE",gold);number(r,80,50,s.score,gold);
            txt(r,112,50,"BEST X",green);number(r,148,50,s.best,green);
            r.fill_rect(64,65,72,14,green);r.fill_rect(65,66,70,12,ink);
            center(r,100,68,"AGAIN",green);
        }
    }
    r.fill_rect(0,98,W,22,ink);
    button(r,6,50,"BACK",false,green);
    button(r,62,58,"< LEFT",ty>=100&&ty<114&&tx>=62&&tx<120,gold);
    button(r,122,72,"RIGHT >",ty>=100&&ty<114&&tx>=122&&tx<194,green);
    r.fill_rect(6,116,62,1,red);r.fill_rect(68,116,64,1,gold);r.fill_rect(132,116,62,1,green);
}
}
void reset(){s=State{};}
void frame(Target target,int x,int y){
    // Unsigned tick wraps safely, and menu entry must be released first.
    ++s.tick;update(x,y);
    Surface surface(target);IrieRasta r(surface);draw(r,x,y);
}
}
