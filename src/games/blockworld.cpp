// BLOCKWORLD: an original tiny first-person voxel sandbox for RAITH.
// The world is game data; all drawing goes through the pinned RAITH Game API.
#include "common.h"
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace {
using namespace arcade_game;
constexpr int W=28,D=28,H=12;
constexpr int vx=24,vy=54,vw=752,vh=330,step=5;
constexpr float pi=3.14159265358979f;
enum Block : uint8_t { Air,Grass,Dirt,Stone,Wood,Leaves,Sand,Brick };
constexpr Block palette[]={Grass,Stone,Wood,Brick,Sand};
constexpr const char* names[]={"GRASS","STONE","WOOD","BRICK","SAND"};
constexpr Color colors[]={0x70B74BFFu,0x8B99A1FFu,0xB28750FFu,0xC56C4EFFu,0xE4C987FFu};
constexpr Color skyTop=0x519BD9FFu,skyBottom=0xC5E8EDFFu,ink=0x111F24FFu;
struct Vec {float x,y,z;};
struct Hit {bool yes=false;int x=0,y=0,z=0,px=0,py=0,pz=0,face=0;float t=0;Vec p{};Block block=Air;};
struct World {
    uint8_t cell[H][D][W]{};
    float x=14.5f,y=5.5f,feet=4.f,yaw=pi/2,pitch=-0.08f;
    int selected=0,broken=0,built=0,tick=0,flash=0;
    bool held=true,drag=false;uint32_t finger=0;int lastX=0,lastY=0;
} s;
bool inside(int x,int y,int z){return x>=0&&x<W&&y>=0&&y<D&&z>=0&&z<H;}
Block get(int x,int y,int z){return inside(x,y,z)?Block(s.cell[z][y][x]):Air;}
void set(int x,int y,int z,Block b){if(inside(x,y,z))s.cell[z][y][x]=b;}
int floori(float x){return int(std::floor(x));}
uint32_t hash(int x,int y,int z){
    uint32_t v=uint32_t(x)*73856093u ^ uint32_t(y)*19349663u ^ uint32_t(z)*83492791u;
    v^=v>>16;v*=0x7FEB352Du;v^=v>>15;v*=0x846CA68Bu;return v^(v>>16);
}
Color blend(Color a,Color b,int t){
    t=clamp(t,0,255);unsigned v=255;
    for(int sh=8;sh<=24;sh+=8)v|=((((a>>sh)&255)*(255-t)+((b>>sh)&255)*t)/255)<<sh;
    return v;
}
Color shade(Color c,int light){
    light=clamp(light,0,255);unsigned v=255;
    for(int sh=8;sh<=24;sh+=8)v|=(((c>>sh)&255)*light/255)<<sh;
    return v;
}
void tree(int x,int y,int ground){
    for(int z=ground+1;z<=ground+3;++z)set(x,y,z,Wood);
    for(int z=ground+3;z<=ground+5;++z)
        for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b){
            if(absval(a)+absval(b)>(z==ground+5?1:3))continue;
            if(get(x+a,y+b,z)==Air)set(x+a,y+b,z,Leaves);
        }
}
void generate(){
    s=World{};
    for(int y=0;y<D;++y)for(int x=0;x<W;++x){
        int h=3+int(1.25f*std::sin(x*.28f)+1.15f*std::cos(y*.32f)+.65f*std::sin((x+y)*.39f));
        h=clamp(h,1,5);
        // Flat clearing and walkable path leading to the landmark.
        if(x>=11&&x<=17&&y>=3&&y<=17)h=3;
        for(int z=0;z<=h;++z)set(x,y,z,z==h?Grass:z>=h-2?Dirt:Stone);
        if(h<=2)set(x,y,h,Sand);
    }
    for(int y=3;y<D-3;y+=4)for(int x=3;x<W-3;x+=4){
        if(x>=10&&x<=18&&y<=18)continue;
        if(hash(x,y,0)%4==0)continue;
        int z=H-1;while(z>0&&get(x,y,z)==Air)--z;
        if(get(x,y,z)==Grass&&z<=6)tree(x,y,z);
    }
    tree(10,12,3);tree(18,10,3);tree(11,19,3);
    // A small arch, visible from spawn, invites exploration and rebuilding.
    for(int z=4;z<=7;++z){set(12,16,z,Stone);set(16,16,z,Stone);}
    for(int x=12;x<=16;++x)set(x,16,7,Brick);
    set(13,16,8,Brick);set(14,16,8,Brick);set(15,16,8,Brick);
    for(int y=8;y<=15;++y)set(14,y,3,Sand);
}
Hit cast(Vec o,Vec d,float limit){
    int x=floori(o.x),y=floori(o.y),z=floori(o.z);
    const int sx=d.x<0?-1:1,sy=d.y<0?-1:1,sz=d.z<0?-1:1;
    const float ax=std::fabs(d.x)>1e-6f?1.f/std::fabs(d.x):1e8f,
                ay=std::fabs(d.y)>1e-6f?1.f/std::fabs(d.y):1e8f,
                az=std::fabs(d.z)>1e-6f?1.f/std::fabs(d.z):1e8f;
    float tx=(sx>0?x+1-o.x:o.x-x)*ax,ty=(sy>0?y+1-o.y:o.y-y)*ay,tz=(sz>0?z+1-o.z:o.z-z)*az;
    int px=x,py=y,pz=z,face=2;float t=0;
    for(int i=0;i<96&&t<=limit;++i){
        Block b=get(x,y,z);
        if(b!=Air)return {true,x,y,z,px,py,pz,face,t,{o.x+d.x*t,o.y+d.y*t,o.z+d.z*t},b};
        if(x<0||y<0||x>=W||y>=D||z<0)break;
        px=x;py=y;pz=z;
        if(tx<=ty&&tx<=tz){t=tx;tx+=ax;x+=sx;face=0;}
        else if(ty<=tz){t=ty;ty+=ay;y+=sy;face=1;}
        else {t=tz;tz+=az;z+=sz;face=2;}
    }
    return {};
}
Vec camera(){return {s.x,s.y,s.feet+1.55f};}
Vec forward(){
    float c=std::cos(s.pitch);
    return {std::cos(s.yaw)*c,std::sin(s.yaw)*c,std::sin(s.pitch)};
}
bool bodyClear(float x,float y,int foot){
    for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2){
        int ix=floori(x+a*.24f),iy=floori(y+b*.24f);
        if(!inside(ix,iy,foot+1)||get(ix,iy,foot)!=Air||get(ix,iy,foot+1)!=Air)return false;
    }return true;
}
bool tryMove(float x,float y){
    if(x<1.3f||y<1.3f||x>W-1.3f||y>D-1.3f)return false;
    int ix=floori(x),iy=floori(y),base=int(s.feet+.01f);
    // Step up one block, or walk down to the highest floor below.
    for(int foot=base+1;foot>=1;--foot){
        if(get(ix,iy,foot-1)!=Air&&bodyClear(x,y,foot)){s.x=x;s.y=y;s.feet=float(foot);return true;}
    }
    return false;
}
void move(float f,float r){
    float co=std::cos(s.yaw),si=std::sin(s.yaw);
    float dx=(co*f+si*r)*.065f,dy=(si*f-co*r)*.065f;
    tryMove(s.x+dx,s.y);tryMove(s.x,s.y+dy);
}
void edit(bool place){
    Hit h=cast(camera(),forward(),6.f);
    if(!h.yes)return;
    if(!place){
        if(h.z>0){set(h.x,h.y,h.z,Air);++s.broken;s.flash=12;tryMove(s.x,s.y);}
    }else{
        int x=h.px,y=h.py,z=h.pz;
        if(!inside(x,y,z)||get(x,y,z)!=Air)return;
        if(absval(x-floori(s.x))<=1&&absval(y-floori(s.y))<=1&&z>=int(s.feet)-1&&z<=int(s.feet)+1)return;
        set(x,y,z,palette[s.selected]);++s.built;s.flash=12;
    }
}
Color material(const Hit& h){
    // Pixel-like procedural textures on each face, no texture assets.
    float u=h.face==0?h.p.y:h.p.x, v=h.face==2?h.p.y:h.p.z;
    int a=floori((u-std::floor(u))*8),b=floori((v-std::floor(v))*8);
    int noise=int(hash(h.x*11+a,h.y*11+b,h.z)%43)-21;
    Color c;
    switch(h.block){
        case Grass:
            c=h.face==2?0x76B94BFFu:(b>=6?0x6B9E43FFu:0x90613CFFu);break;
        case Dirt:c=0x916342FFu;break;
        case Stone:c=0x909A9DFFu;break;
        case Wood:c=h.face==2?0xC19B66FFu:((a%3==0)?0x80552FFFu:0xA57845FFu);break;
        case Leaves:c=0x4D9C46FFu;noise*=2;break;
        case Sand:c=0xDFCA8BFFu;break;
        case Brick:c=(b==0||((a+(b>=4?2:0))%4==0))?0xCCB6A1FFu:0xB85E48FFu;break;
        default:c=0x888888FFu;break;
    }
    int light=(h.face==2?240:h.face==0?167:195)+noise;
    return shade(c,light);
}
Color sky(Vec d){
    int t=clamp(int((d.z+.06f)*240),0,255);
    Color c=blend(skyBottom,skyTop,t);
    // Clouds on a high virtual plane, and a small sun in the east.
    if(d.z>.06f){
        float a=s.x+d.x*(18.f/d.z),b=s.y+d.y*(18.f/d.z);
        int x=floori(a/4),y=floori(b/4);
        if(hash(x,y,11)%9<2)c=blend(c,0xF5FAEEFFu,145);
        if(d.x*.51f+d.y*.28f+d.z*.81f>.995f*std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z))c=0xFFF2B0FFu;
    }return c;
}
void render(Game& g){
    Vec o=camera(),f=forward();
    float co=std::cos(s.yaw),si=std::sin(s.yaw),cp=std::cos(s.pitch),sp=std::sin(s.pitch);
    Vec right{si,-co,0},up{-co*sp,-si*sp,cp};
    for(int y=0;y<vh;y+=step){
        float b=(1.f-2.f*(y+step*.5f)/vh)*.57f;
        for(int x=0;x<vw;x+=step){
            float a=(2.f*(x+step*.5f)/vw-1.f)*1.02f;
            Vec d{f.x+a*right.x+b*up.x,f.y+a*right.y+b*up.y,f.z+b*up.z};
            Hit h=cast(o,d,34.f);
            Color c=h.yes?blend(material(h),skyBottom,clamp(int((h.t-5)*7),0,170)):sky(d);
            g.rect(vx+x,vy+y,x+step>vw?vw-x:step,y+step>vh?vh-y:step,c);
        }
    }
    // A tiny center reticle and the currently targeted block indicator.
    int x=vx+vw/2,y=vy+vh/2;Hit target=cast(o,f,6.f);
    Color c=target.yes?white:0xABC9CFFFu;
    g.rect(x-11,y-1,8,3,ink);g.rect(x+4,y-1,8,3,ink);
    g.rect(x-1,y-11,3,8,ink);g.rect(x-1,y+4,3,8,ink);
    g.rect(x-10,y,6,1,c);g.rect(x+5,y,6,1,c);g.rect(x,y-10,1,6,c);g.rect(x,y+5,1,6,c);
    if(s.flash>0){--s.flash;g.rect(x-17,y-17,35,2,white);g.rect(x-17,y+15,35,2,white);g.rect(x-17,y-15,2,30,white);g.rect(x+16,y-15,2,30,white);}
    // In-world HUD over the picture: block palette and a simple held block.
    g.rect(vx+8,vy+8,190,25,ink);g.text(vx+15,vy+25,"DRAG TO LOOK",14,white);
    g.rect(vx+8,vy+vh-32,250,24,ink);
    char stat[48];std::snprintf(stat,sizeof(stat),"MINED %d  /  BUILT %d",s.broken,s.built);
    float fs=13;while(fs>9&&g.text_width(stat,fs)>235)fs-=1;
    g.text(vx+15,vy+vh-15,stat,fs,white);
    int bx=vx+vw-90,by=vy+vh-68;
    Color held=colors[s.selected];
    // Isometric held block silhouette using RAITH pixel spans.
    for(int j=0;j<20;++j)g.rect(bx+20-j,by+j,2*j+1,1,shade(held,255));
    for(int j=0;j<20;++j)g.rect(bx+j,by+20+j,40-2*j,1,shade(held,255));
    for(int j=0;j<20;++j){g.rect(bx,by+20+j,20,1,shade(held,170));g.rect(bx+20,by+20+j,20,1,shade(held,210));}
    for(int j=0;j<20;++j){g.rect(bx+j,by+40+j,20-j,1,shade(held,170));g.rect(bx+20,by+40+j,20-j,1,shade(held,210));}
}
void label(Game& g,int x,int y,const char* str,int size,int max,Color c){
    while(size>9&&g.text_width(str,size)>max)--size;g.text(x,y,str,size,c);
}
}
void reset_blockworld(){generate();}
void blockworld(raith::Game& g){
    ++s.tick;
    Touch::Contact p[10];auto n=g.touch().get(p,10);
    bool pressed[6]={};
    for(unsigned i=0;i<n;++i){
        int x=p[i].x,y=p[i].y;
        if(y>=400&&y<456&&x>=232&&x<778){
            int k=(x-232)/91;if(k<6&&(x-232)%91<85)pressed[k]=true;
        }
    }
    if(!s.held&&n){
        int x=p[0].x,y=p[0].y;
        if(y>=8&&y<46&&x>=460&&x<775){int k=(x-460)/63;if(k<5)s.selected=k;}
        else if(pressed[4])edit(false);else if(pressed[5])edit(true);
        if(x>=vx&&x<vx+vw&&y>=vy&&y<vy+vh){s.drag=true;s.lastX=x;s.lastY=y;}
    }
    if(s.drag&&n){
        int x=p[0].x,y=p[0].y;
        if(x>=vx&&x<vx+vw&&y>=vy&&y<vy+vh){
            s.yaw+=(x-s.lastX)*.006f;s.pitch+=(y-s.lastY)*.005f;
            if(s.pitch>1.15f)s.pitch=1.15f;if(s.pitch<-1.15f)s.pitch=-1.15f;
            s.lastX=x;s.lastY=y;
        }else s.drag=false;
    }
    if(!n)s.drag=false;
    s.held=n!=0;
    float f=float(pressed[1])-float(pressed[3]),r=float(pressed[2])-float(pressed[0]);
    if(f||r)move(f,r);
    g.clear(ink);g.rect(0,0,800,48,0x233936FFu);
    label(g,24,28,"BLOCKWORLD",26,265,0xB9F19CFFu);
    label(g,24,45,"RAITH  /  VOXEL SANDBOX",10,300,0x94B2A7FFu);
    label(g,335,28,names[s.selected],16,120,0xEDF4DFFFu);
    for(int i=0;i<5;++i){
        int x=460+i*63;g.rect(x,8,58,38,i==s.selected?white:0x52736AFFu);
        g.rect(x+2,10,54,34,0x182925FFu);
        g.rect(x+10,15,38,23,colors[i]);g.rect(x+10,15,38,4,shade(colors[i],240));
        g.rect(x+10,34,38,4,shade(colors[i],155));
    }
    render(g);
    const char* buttons[]={"LEFT","FWD","RIGHT","REV","MINE","PLACE"};
    for(int i=0;i<6;++i){
        int x=232+i*91;
        g.rect(x,400,85,56,pressed[i]?green:gray);
        g.rect(x+2,402,81,52,pressed[i]?0x205832FFu:0x10201EFFu);
        int size=17;while(size>9&&g.text_width(buttons[i],size)>73)--size;
        center(g,x+42,430+size/3,buttons[i],size);
    }
}
