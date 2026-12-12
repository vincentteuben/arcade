// Doekie Test Park - Timo builds, Doekie tests. Original RAITH game.
// Fixed-size side-on toy track, deliberately not a real coaster simulator.
#include "common.h"
#include <cmath>

namespace {
using namespace arcade_game;
constexpr Color sky=0x9DE1FAFFu, navy=0x173B67FFu, grass=0x7EC749FFu,
    ground=0x51983CFFu, cream=0xF5EBDDFFu, rail=0xE94A39FFu,
    shade=0x9C292BFFu, gold=0xFFD04CFFu, steel=0x337AC7FFu;
constexpr int count=8, left=48, pitch=88, baseY=247, floorY=286;
enum Piece { Empty, Straight, Up, Down, Jump, Boost, Loop };
enum Mode { Build, Ride, Tumble, Passed, Retry };
struct Point {int x,y;};
struct State {
    Piece track[count]{};
    int level=0, stars=0, tool=Straight, slot=0, progress=0, speed=4, height=0;
    int crashX=0, crashY=0, tick=0;
    Mode mode=Build;
    bool held=true, dirty=true, free=false, awarded=false;
} s;
constexpr Piece puzzles[4][count]={
    {Straight,Empty,Straight,Up,Down,Empty,Straight,Straight},
    {Boost,Up,Empty,Down,Jump,Empty,Straight,Straight},
    {Straight,Up,Empty,Down,Boost,Jump,Empty,Straight},
    {Boost,Empty,Up,Up,Down,Empty,Jump,Straight}
};
constexpr int delta(Piece p){return p==Up?1:p==Down?-1:0;}
constexpr int cap(int v,int a,int b){return v<a?a:v>b?b:v;}
constexpr int next_speed(Piece p,int v){
    return p==Boost?10:p==Up?cap(v-2,0,10):p==Down?cap(v+3,0,10):v;
}
constexpr bool can_ride(Piece p,int h,int v){
    return p!=Empty && h+delta(p)>=0 && h+delta(p)<=4 &&
        (p!=Up||v>=3) && (p!=Jump||v>=6) && (p!=Loop||v>=7);
}
constexpr bool solution(const Piece (&p)[count]){
    int h=0,v=4;
    for(int i=0;i<count;++i){
        if(!can_ride(p[i],h,v))return false;
        h+=delta(p[i]);v=next_speed(p[i],v);
    }
    return h==0;
}
constexpr Piece sample[count]={Boost,Up,Straight,Down,Jump,Loop,Straight,Straight};
constexpr Piece gap[count]={Straight,Empty,Straight,Straight,Straight,Straight,Straight,Straight};
constexpr Piece slow[count]={Straight,Jump,Straight,Straight,Straight,Straight,Straight,Straight};
static_assert(solution(sample) && !solution(gap) && !solution(slow),"Toy track rules");
void load(){
    for(int i=0;i<count;++i)s.track[i]=s.free?Empty:puzzles[s.level%4][i];
    s.mode=Build;s.tool=Straight;s.awarded=false;s.dirty=true;
}
int elevation(int i){
    int h=0;for(int j=0;j<i;++j)h=cap(h+delta(s.track[j]),0,4);return h;
}
// Local path in fixed point: t=0..256; all pieces connect at tile boundaries.
Point path(Piece p,int t,int w,int h){
    int x=w*t/256,y=0;
    if(p==Up||p==Down)y=-delta(p)*32*t/256;
    if(p==Jump)y=-26*4*t*(256-t)/65536;
    if(p==Loop){
        if(t<48)x=w*t/96;
        else if(t>208)x=w/2+w*(t-208)/96;
        else {
            const float a=6.283185307f*float(t-48)/160.0f;
            x=w/2+int(24*std::sin(a));y=int(24*(std::cos(a)-1));
        }
    }
    return {x,h+y};
}
Point track_point(int i,int t){
    auto p=path(s.track[i],t,pitch,baseY-32*elevation(i));p.x+=left+i*pitch;return p;
}
// Rect-only raster art. No external images, vector paths or heap allocation.
void box(Game& g,int x,int y,int w,int h,Color c){
    g.rect(x,y,w,h,navy);g.rect(x+2,y+2,w-4,h-4,c);
    g.rect(x+4,y+4,w-8,3,white);
}
void cloud(Game& g,int x,int y){
    g.rect(x,y+8,78,13,white);g.rect(x+12,y,27,19,white);g.rect(x+35,y+4,29,17,white);
}
void tree(Game& g,int x,int y){
    g.rect(x-4,y-15,8,22,0x95623CFFu);
    g.rect(x-17,y-41,34,29,ground);g.rect(x-11,y-49,22,12,grass);
    g.rect(x-17,y-41,12,20,grass);
}
void star(Game& g,int x,int y,Color c){
    for(int j=0;j<28;++j){
        int w=j<10?2+j/2:j<16?14-(j-10):j<22?8-(j-16)/2:5+(j-22)/2;
        g.rect(x-w,y-14+j,2*w+1,1,c);
    }
}
void triangle(Game& g,int x,int y,int r,Color c){
    for(int i=0;i<r;++i)g.rect(x+i,y-r+i,1,2*(r-i),c);
}
void check(Game& g,int x,int y,Color c){
    for(int i=0;i<10;++i)g.rect(x+i,y+i,5,5,c);
    for(int i=0;i<20;++i)g.rect(x+10+i,y+10-i,5,5,c);
}
void cross_icon(Game& g,int x,int y,Color c){
    for(int i=0;i<24;++i){g.rect(x+i,y+i,4,4,c);g.rect(x+i,y+23-i,4,4,c);}
}
void doekie(Game& g,int x,int y,int k,bool flying=false){
    // Round embroidered face, floppy ears and a folded cloth, not a dog.
    auto r=[&](int a,int b,int w,int h,Color c){g.rect(x+a*k,y+b*k,w*k,h*k,c);};
    const Color shadow=0xC5B8A7FFu, stitch=0x59483DFFu;
    if(flying){r(-15,-11,10,5,cream);r(5,-11,10,5,cream);}
    else {r(-13,-12,5,16,shadow);r(8,-12,5,16,shadow);
        r(-13,-12,3,13,cream);r(10,-12,3,13,cream);}
    r(-7,-15,14,12,shadow);r(-9,-12,18,7,cream);r(-7,-15,14,10,cream);
    r(-5,-4,10,6,cream);r(-8,2,16,5,cream);r(-11,7,22,5,cream);
    r(0,0,3,11,shadow);r(-4,-11,2,2,stitch);r(3,-11,2,2,stitch);
    r(-1,-8,3,2,stitch);r(0,-6,1,2,stitch);
    r(-7,-7,4,1,stitch);r(4,-7,4,1,stitch);
    r(-7,-5,4,1,stitch);r(4,-5,4,1,stitch);
}
void timo(Game& g,int x,int y){
    // Original small builder sprite: blond hair, green striped shirt.
    g.rect(x-11,y-28,22,23,0xF4C69BFFu);
    g.rect(x-13,y-31,25,9,0xE4B84FFFu);g.rect(x-13,y-23,5,7,0xE4B84FFFu);
    g.rect(x-6,y-19,3,3,navy);g.rect(x+4,y-19,3,3,navy);
    g.rect(x-3,y-11,9,2,navy);
    g.rect(x-15,y-5,30,21,0x67BF4EFFu);
    for(int j=0;j<3;++j)g.rect(x-15,y-3+j*7,30,3,navy);
    g.rect(x-11,y+16,10,10,navy);g.rect(x+2,y+16,10,10,navy);
    g.rect(x-12,y+25,12,4,white);g.rect(x+2,y+25,12,4,white);
    g.rect(x+17,y-7,13,9,0xF4C69BFFu);g.rect(x+25,y-15,17,12,rail);
    g.rect(x+28,y-18,5,3,rail);g.rect(x+36,y-18,5,3,rail);
}
void rail_piece(Game& g,Piece p,int x,int y,int w,Color c,bool tiny=false){
    if(p==Empty){
        if(tiny)cross_icon(g,x+w/2-13,y-11,shade);
        else for(int j=4;j<w-4;j+=13)g.rect(x+j,y,7,3,white);
        return;
    }
    // Draw ties and continuous small overlapping samples; no gaps at low FPS.
    const int stride=tiny?12:8;
    for(int t=0;t<=256;t+=stride){
        if(p==Jump&&t>64&&t<192)continue;
        Point a=path(p,t,w,y);
        if(tiny)a.y=y+(a.y-y)/2;
        g.rect(x+a.x-2,a.y-1,tiny?6:8,tiny?5:7,c);
        if(!tiny)g.rect(x+a.x-2,a.y+5,8,3,shade);
    }
    if(p==Boost){
        for(int j=0;j<3;++j)triangle(g,x+w/4+j*12,y-8,8,gold);
    }
}
void cart(Game& g,int x,int y,bool rider=true){
    if(rider)doekie(g,x,y-24,1);
    g.rect(x-18,y-18,36,13,shade);g.rect(x-18,y-18,36,8,rail);
    g.rect(x-14,y-17,9,5,gold);g.rect(x+7,y-17,8,5,gold);
    g.rect(x-14,y-5,8,6,navy);g.rect(x+6,y-5,8,6,navy);
}
void gate(Game& g,int x,int y,bool end){
    g.rect(x-12,y-42,6,44,navy);g.rect(x+7,y-42,6,44,navy);
    g.rect(x-13,y-45,27,12,gold);
    for(int i=0;i<3;++i)g.rect(x-11+i*9,y-43,5,8,end?navy:ground);
}
void tool_button(Game& g,int i,Piece p){
    int x=24+i*108;
    box(g,x,325,100,64,s.tool==p?gold:cream);
    bool locked=p==Loop&&s.stars==0&&!s.free;
    if(locked){
        g.rect(x+39,344,22,21,navy);g.rect(x+43,337,14,12,navy);
        g.rect(x+46,340,8,7,cream);g.rect(x+48,351,4,8,gold);
    }else rail_piece(g,p,x+14,359,66,p==Boost?steel:rail,true);
}
void draw(Game& g){
    g.clear(navy);
    g.rect(12,75,776,242,sky);
    cloud(g,86,99);cloud(g,310,88);cloud(g,565,108);
    g.rect(12,270,776,47,grass);g.rect(12,289,776,28,ground);
    for(int x=20;x<780;x+=26)g.rect(x,294,13,3,grass);
    tree(g,27,269);tree(g,771,269);
    g.text(24,43,"DOEKIE TEST PARK",32,white);
    star(g,480,32,gold);number(g,501,43,s.stars,gold);
    timo(g,715,37);
    // Supports first; foreground tracks stay legible against a quiet backdrop.
    for(int i=0;i<count;++i){
        int x=left+i*pitch,h=elevation(i),y=baseY-h*32;
        Piece p=s.track[i];int end=baseY-32*cap(h+delta(p),0,4);
        g.rect(x,276,88,2,cream);
        g.rect(x,278,2,9,cream);
        if(p!=Empty){
            int a=cap(y+9,88,270),b=cap(end+9,88,270);
            g.rect(x+3,a,7,270-a,steel);g.rect(x+pitch-12,b,7,270-b,steel);
            g.rect(x,270,16,5,navy);g.rect(x+pitch-16,270,16,5,navy);
        }
    }
    for(int i=0;i<count;++i){
        int x=left+i*pitch,h=elevation(i);
        Piece p=s.track[i];int y=baseY-32*h;
        if(h+delta(p)<0||h+delta(p)>4)rail_piece(g,Empty,x,y,pitch,shade);
        else rail_piece(g,p,x,y,pitch,p==Boost?steel:p==Jump?gold:rail);
    }
    gate(g,left-6,baseY,false);gate(g,left+count*pitch+3,baseY,true);
    if(s.mode==Ride){
        Point p=track_point(s.slot,s.progress);cart(g,p.x,p.y-4);
    }else if(s.mode==Tumble){
        int x=cap(s.crashX+s.tick*3,26,772);
        int y=cap(s.crashY-12-s.tick*4+s.tick*s.tick/2,104,floorY-15);
        cart(g,s.crashX,cap(s.crashY+s.tick*5,95,floorY-4),false);
        doekie(g,x,y,1,true);
    }else if(s.mode==Passed){
        cart(g,746,baseY-4);check(g,368,109,ground);
        star(g,347,106,gold);star(g,417,106,gold);
    }else if(s.mode==Retry){
        doekie(g,cap(s.crashX,26,772),floorY-13,1,true);
        // Friendly marker: edit this tile and try again. No lost pieces or stars.
        int x=left+s.slot*pitch;g.rect(x+4,281,80,5,gold);
    }else cart(g,left,baseY-4);
    const Piece tools[]={Straight,Up,Down,Jump,Boost,Loop,Empty};
    for(int i=0;i<7;++i)tool_button(g,i,tools[i]);
    box(g,244,400,154,56,s.free?gold:steel);
    // Free building icon: stack of bricks.
    g.rect(294,417,49,22,rail);g.rect(301,410,12,8,rail);g.rect(325,410,12,8,rail);
    g.rect(304,432,49,11,gold);
    box(g,410,400,154,56,s.mode==Passed&&!s.free?gold:0x70849AFFu);
    triangle(g,470,428,16,navy);g.rect(493,412,5,32,navy);
    box(g,576,400,200,56,s.mode==Ride||s.mode==Tumble?steel:0x20B950FFu);
    if(s.mode==Ride||s.mode==Tumble)g.rect(666,416,24,24,white);
    else triangle(g,663,428,18,white);
}
void begin(){
    s.slot=0;s.progress=0;s.speed=4;s.height=0;s.mode=Ride;s.dirty=true;
}
void crash(int t){
    auto p=track_point(s.slot,t);
    s.crashX=p.x;s.crashY=cap(p.y,100,floorY-5);s.tick=0;s.mode=Tumble;
}
void advance(){
    if(s.mode==Tumble){
        if(++s.tick>=16)s.mode=Retry;
        s.dirty=true;return;
    }
    if(s.mode!=Ride)return;
    s.dirty=true;
    Piece p=s.track[s.slot];
    if(!can_ride(p,s.height,s.speed)){crash(32);return;}
    s.progress+=cap(s.speed*5,16,48);
    if(s.progress<256)return;
    s.height+=delta(p);s.speed=next_speed(p,s.speed);
    if(s.slot==count-1){
        if(s.height!=0){crash(256);return;}
        s.mode=Passed;
        if(!s.free&&!s.awarded){++s.stars;s.awarded=true;}
        return;
    }
    ++s.slot;s.progress=0;
}
void input(Game& g){
    Touch::Contact p[10];const auto n=g.touch().get(p,10);
    if(n&&!s.held){
        const int x=p[0].x,y=p[0].y;
        if(y>=400&&y<456&&x>=576&&x<776){
            if(s.mode==Ride||s.mode==Tumble)s.mode=Build;else begin();
            s.dirty=true;
        }else if(s.mode!=Ride&&s.mode!=Tumble){
            if(y>=400&&y<456&&x>=244&&x<398){
                s.free=!s.free;load();
            }else if(y>=400&&y<456&&x>=410&&x<564&&s.mode==Passed&&!s.free){
                s.level=(s.level+1)%4;load();
            }else if(y>=325&&y<389&&x>=24&&x<772){
                const int i=(x-24)/108;
                const Piece tools[]={Straight,Up,Down,Jump,Boost,Loop,Empty};
                if(i<7&&(tools[i]!=Loop||s.stars>0||s.free)){s.tool=tools[i];s.dirty=true;}
            }else if(y>=80&&y<317&&x>=left&&x<left+count*pitch){
                s.track[(x-left)/pitch]=Piece(s.tool);s.mode=Build;s.dirty=true;
            }
        }
    }
    s.held=n!=0;
}
}
void reset_doekie(){s=State{};load();}
void doekie_test_park(raith::Game& g){
    input(g);advance();
    if(s.dirty){draw(g);s.dirty=false;}
}
