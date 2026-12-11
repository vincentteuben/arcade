// PRISM / 2026 -- original light-network puzzle, rendered only with RAITH.
#include "common.h"
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace {
using namespace arcade_game;
constexpr int C=6,R=5,N=C*R, core=14, pitch=62, bx=34,by=75;
constexpr int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
constexpr float pi=3.14159265358979f;
constexpr Color ink=0x080D20FFu, aqua=0x75FFF0FFu, violet=0xAD92FFFFu,
    pale=0xE6F3FFFFu, muted=0x8396BDFFu, amber=0xFFBD78FFu;

struct Tile {unsigned mask=0,answer=0; int anim=0; bool lit=false;};
struct Particle {float x=0,y=0,vx=0,vy=0;int life=0;Color color=aqua;};
struct State {
    Tile t[N]; Particle fx[96];
    uint32_t rng=1; int level=1,moves=0,tick=0,lit=0,links=0,target=0,selected=-1,winAge=0,fxCursor=0;
    bool held=true,won=false;
} s;

uint32_t prism_rng(){s.rng^=s.rng<<13;s.rng^=s.rng>>17;s.rng^=s.rng<<5;return s.rng;}
int cx(int i){return bx+(i%C)*pitch+pitch/2;}
int cy(int i){return by+(i/C)*pitch+pitch/2;}
int adjacent(int i,int d){
    int x=i%C+dx[d], y=i/C+dy[d];return x<0||x>=C||y<0||y>=R?-1:y*C+x;
}
unsigned rotate(unsigned m){return ((m<<1)|(m>>3))&15u;}
void connect(int i,int d){
    int j=adjacent(i,d);if(j<0)return;
    if(!(s.t[i].answer&(1u<<d)))++s.target;
    s.t[i].answer|=1u<<d;s.t[j].answer|=1u<<((d+2)%4);
}
void evaluate(){
    for(auto& t:s.t)t.lit=false;
    int queue[N],head=0,tail=0;queue[tail++]=core;s.t[core].lit=true;
    while(head<tail){
        int i=queue[head++];
        for(int d=0;d<4;++d)if(s.t[i].mask&(1u<<d)){
            int j=adjacent(i,d);
            if(j>=0&&(s.t[j].mask&(1u<<((d+2)%4)))&&!s.t[j].lit){
                s.t[j].lit=true;queue[tail++]=j;
            }
        }
    }
    s.lit=tail;s.links=0;
    for(int i=0;i<N;++i)for(int d=1;d<=2;++d)if(s.t[i].mask&(1u<<d)){
        int j=adjacent(i,d);if(j>=0&&(s.t[j].mask&(1u<<((d+2)%4))))++s.links;
    }
    s.won=s.lit==N&&s.links==s.target;
}
void start(int level){
    s=State{};s.level=level;s.rng=0xA7319F21u ^ (uint32_t(level)*0x9E3779B9u);
    if(!s.rng)s.rng=1;
    // Randomized spanning tree from the source; a few loops add alternate routes.
    bool seen[N]={};int stack[N],n=1;stack[0]=core;seen[core]=true;
    while(n){
        int i=stack[n-1],options[4],count=0;
        for(int d=0;d<4;++d){int j=adjacent(i,d);if(j>=0&&!seen[j])options[count++]=d;}
        if(!count){--n;continue;}
        int d=options[prism_rng()%count],j=adjacent(i,d);connect(i,d);seen[j]=true;stack[n++]=j;
    }
    for(int k=0;k<4+level%4;++k){
        int i=prism_rng()%N,d=prism_rng()%4;
        if(adjacent(i,d)>=0)connect(i,d);
    }
    for(int i=0;i<N;++i){
        s.t[i].mask=s.t[i].answer;
        if(i!=core){int turns=1+prism_rng()%3;while(turns--)s.t[i].mask=rotate(s.t[i].mask);}
    }
    evaluate();
    if(s.won){for(int i=0;i<N;++i)if(i!=core&&rotate(s.t[i].mask)!=s.t[i].mask){s.t[i].mask=rotate(s.t[i].mask);break;}evaluate();}
}
Color mix(Color a,Color b,int t){
    t=clamp(t,0,255);unsigned out=255;
    for(int shift=8;shift<=24;shift+=8){
        unsigned x=(a>>shift)&255,y=(b>>shift)&255;
        out|=((x*(255-t)+y*t)/255)<<shift;
    }return out;
}
void rounded(Game& g,int x,int y,int w,int h,int r,Color color){
    if(w<=0||h<=0)return;
    r=clamp(r,0,(w<h?w:h)/2);
    g.rect(x,y+r,w,h-2*r,color);
    for(int j=0;j<r;++j){
        int q=r-j-1, a=0;
        while(a<r&&a*a+q*q<=r*r)++a;
        int inset=r-a;
        g.rect(x+inset,y+j,w-2*inset,1,color);
        g.rect(x+inset,y+h-1-j,w-2*inset,1,color);
    }
}
void ring(Game& g,int x,int y,int r,int width,Color color,Color inside){
    disk(g,x,y,r,color);disk(g,x,y,r-width,inside);
}
// Thick, round-capped line, using fast rectangular spans when axis-aligned.
void beam(Game& g,int x,int y,int a,int b,int radius,Color color){
    if(x==a){int lo=y<b?y:b,hi=y>b?y:b;g.rect(x-radius,lo,2*radius+1,hi-lo+1,color);}
    else if(y==b){int lo=x<a?x:a,hi=x>a?x:a;g.rect(lo,y-radius,hi-lo+1,2*radius+1,color);}
    else {
        int steps=absval(a-x)>absval(b-y)?absval(a-x):absval(b-y);
        for(int i=0;i<=steps;i+=2){
            int px=x+(a-x)*i/steps,py=y+(b-y)*i/steps;
            g.rect(px-radius,py-radius,2*radius+1,2*radius+1,color);
        }
    }
    disk(g,a,b,radius,color);
}
void burst(int x,int y,int count,Color color){
    for(int i=0;i<count;++i){
        auto& p=s.fx[s.fxCursor++%96];float a=float(prism_rng()%360)*pi/180.f;
        float speed=0.8f+float(prism_rng()%36)/10.f;
        p={float(x),float(y),std::cos(a)*speed,std::sin(a)*speed,24+int(prism_rng()%28),color};
    }
}
void turn(int i){
    if(i==core||s.won||s.t[i].anim)return;
    bool before=s.won;s.selected=i;s.t[i].mask=rotate(s.t[i].mask);s.t[i].anim=8;++s.moves;
    evaluate();burst(cx(i),cy(i),9,s.t[i].lit?aqua:violet);
    if(!before&&s.won){s.winAge=0;for(int j=0;j<N;j+=3)burst(cx(j),cy(j),8,j%2?aqua:violet);}
}
void hint(){
    if(s.won)return;
    int i=-1;
    for(int j=0;j<N;++j)if(j!=core&&s.t[j].mask!=s.t[j].answer&&!s.t[j].anim){i=j;break;}
    if(i<0)return;
    // One clockwise step toward a known solution; counts as a normal move.
    turn(i);
}
void fit(Game& g,int x,int y,const char* text,float size,int width,Color color){
    while(size>9&&g.text_width(text,size)>width)size-=1;
    g.text(x,y,text,size,color);
}
void button(Game& g,int x,int y,int w,int h,const char* text,Color color,bool active=true){
    Color edge=active?mix(color,ink,65):0x30405CFFu;
    rounded(g,x,y,w,h,10,edge);
    rounded(g,x+1,y+1,w-2,h-2,9,active?0x182940FFu:0x10182AFFu);
    float size=18;while(size>10&&g.text_width(text,size)>w-16)size-=1;
    g.text(x+(w-g.text_width(text,size))/2,y+h/2+size/3,text,size,active?color:muted);
}
void background(Game& g){
    g.clear(ink);
    for(int y=0;y<480;y+=4){
        int t=y<250?y:500-y;
        g.rect(0,y,800,4,mix(0x080D20FFu,0x1B2347FFu,t/2));
    }
    // Subtle star field, parallax and horizon.
    for(int i=0;i<72;++i){
        int x=(i*173+19+(s.tick/(5+i%4)))%800,y=(i*97+21)%480;
        Color c=mix(0x24334DFFu,0x667BA5FFu,(i*31+s.tick/3)%90);
        g.rect(x,y,i%7==0?2:1,1,c);
    }
    for(int x=20;x<800;x+=40)g.rect(x,65,1,1,0x667BA5FFu);
}
void tile(Game& g,int i){
    auto& t=s.t[i];int x=cx(i),y=cy(i);bool src=i==core;
    Color light=src?amber:aqua;
    Color face=t.lit?0x152D3EFFu:0x151D34FFu;
    Color edge=t.lit?0x397A83FFu:0x34415FFFu;
    if(i==s.selected)edge=violet;
    rounded(g,x-28,y-27,56,57,9,0x080D1CFFu);
    rounded(g,x-27,y-28,54,54,9,edge);
    rounded(g,x-26,y-27,52,52,8,face);
    rounded(g,x-23,y-24,46,9,4,mix(face,edge,65));
    if(src){rounded(g,x-25,y-26,50,50,8,0x46394BFFu);}
    int intensity=140+int(70*std::sin((s.tick-i*3)*0.065f));
    Color glow=t.lit?mix(face,light,66):0x212D48FFu;
    Color wire=t.lit?mix(0x2BB8BDFFu,light,intensity):0x596884FFu;
    Color shine=t.lit?0xD6FFF7FFu:0x8192B0FFu;
    for(int d=0;d<4;++d)if(t.mask&(1u<<d)){
        int vx=dx[d],vy=dy[d],ex,ey;
        if(t.anim){
            float a=-pi/2*float(t.anim)/8.f,co=std::cos(a),si=std::sin(a);
            ex=x+int(25*(vx*co-vy*si));ey=y+int(25*(vx*si+vy*co));
        }else{ex=x+25*vx;ey=y+25*vy;}
        beam(g,x,y,ex,ey,6,glow);
        beam(g,x,y,ex,ey,3,wire);
        beam(g,x,y,ex,ey,1,shine);
        int j=adjacent(i,d);
        bool paired=j>=0&&(s.t[j].mask&(1u<<((d+2)%4)));
        if(!t.anim&&paired){
            Color bridge=t.lit&&s.t[j].lit?wire:0x576581FFu;
            // Span the gap to the adjacent tile. Both endpoints draw the same color family.
            beam(g,ex,ey,x+31*vx,y+31*vy,2,bridge);
            if(t.lit&&s.t[j].lit){
                int f=(s.tick+i*7)%29;
                disk(g,x+f*vx,y+f*vy,2,0xF5FFFFFFu);
            }
        }else if(!t.anim){
            disk(g,ex,ey,3,t.lit?amber:0x8997B6FFu);
        }
    }
    if(src){
        disk(g,x,y,14,0x6B4B5DFFu);disk(g,x,y,11,amber);disk(g,x,y,7,0xFFF4DCFFu);
        g.rect(x-1,y-5,3,11,0xB77860FFu);g.rect(x-5,y-1,11,3,0xB77860FFu);
    }else{
        disk(g,x,y,9,glow);disk(g,x,y,6,wire);disk(g,x,y,3,shine);
    }
    if(t.anim)--t.anim;
}
void panel(Game& g){
    rounded(g,435,75,341,310,16,0x435275FFu);
    rounded(g,436,76,339,308,15,0x111C32FFu);
    rounded(g,448,88,315,38,10,0x1A2A47FFu);
    fit(g,460,113,"NETWORK STATUS",17,280,muted);
    int x=506,y=190,r=47;
    ring(g,x,y,r,6,0x283B56FFu,0x111C32FFu);
    int end=s.lit*120/N;
    for(int i=0;i<end;++i){
        float a=float(i)*2*pi/120.f-pi/2;
        disk(g,x+int((r-3)*std::cos(a)),y+int((r-3)*std::sin(a)),3,mix(violet,aqua,i*255/120));
    }
    char label[32];std::snprintf(label,sizeof(label),"%d%%",s.lit*100/N);center(g,x,y+8,label,24,pale);
    fit(g,570,155,"ENERGIZED",15,190,muted);
    std::snprintf(label,sizeof(label),"%02d / %02d",s.lit,N);fit(g,570,184,label,26,190,aqua);
    fit(g,570,211,"LINKS ALIGNED",14,190,muted);
    std::snprintf(label,sizeof(label),"%02d / %02d",s.links,s.target);fit(g,570,235,label,20,190,violet);
    g.rect(450,253,311,1,0x344460FFu);
    fit(g,452,277,"MOVES",14,130,muted);
    std::snprintf(label,sizeof(label),"%04d",s.moves);fit(g,452,309,label,26,150,pale);
    fit(g,608,277,"SECTOR",14,130,muted);
    std::snprintf(label,sizeof(label),"%02d",s.level);fit(g,608,309,label,26,140,pale);
    rounded(g,451,324,310,46,8,s.won?0x184D49FFu:0x1C2A44FFu);
    if(s.won){center(g,606,344,"NETWORK RESTORED",17,aqua);center(g,606,362,"NEXT SECTOR UNLOCKED",11,pale);}
    else {center(g,606,344,"TAP A TILE TO ROTATE",14,pale);center(g,606,362,"CONNECT ALL NODES",12,muted);}
}
}
void reset_prism(){start(1);}
void prism(raith::Game& g){
    ++s.tick;
    Touch::Contact p[10];auto count=g.touch().get(p,10);
    if(count&&!s.held){
        int x=p[0].x,y=p[0].y;
        if(y>=by&&y<by+R*pitch&&x>=bx&&x<bx+C*pitch)turn((y-by)/pitch*C+(x-bx)/pitch);
        else if(y>=400&&y<456){
            if(x>=244&&x<406)start(s.level);
            else if(x>=414&&x<576)hint();
            else if(x>=584&&x<776&&s.won)start(s.level+1);
        }
    }
    s.held=count!=0;
    if(s.won&&++s.winAge%18==0&&s.winAge<240){int i=prism_rng()%N;burst(cx(i),cy(i),12,s.winAge%36?aqua:violet);}
    background(g);
    fit(g,34,40,"P R I S M",38,365,aqua);
    fit(g,435,25,"2026  /  LIGHT NETWORK",16,340,violet);
    fit(g,435,49,"RESTORE THE SIGNAL",19,340,pale);
    g.rect(34,58,742,2,0x405A7FFFu);
    g.rect(34,58,120,2,aqua);g.rect(154,58,120,2,violet);
    rounded(g,25,66,390,320,15,0x10182DFFu);
    // Draw tiles, then the inter-cell connectors on top so they don't get covered by the next tile.
    for(int i=0;i<N;++i)tile(g,i);
    for(int i=0;i<N;++i)for(int d=1;d<=2;++d){
        int j=adjacent(i,d);if(j<0||s.t[i].anim||s.t[j].anim)continue;
        if((s.t[i].mask&(1u<<d))&&(s.t[j].mask&(1u<<((d+2)%4)))){
            bool lit=s.t[i].lit&&s.t[j].lit;
            beam(g,cx(i)+25*dx[d],cy(i)+25*dy[d],cx(j)-25*dx[d],cy(j)-25*dy[d],2,lit?aqua:0x536480FFu);
        }
    }
    for(auto& q:s.fx)if(q.life>0){
        q.x+=q.vx;q.y+=q.vy;q.vy+=0.025f;--q.life;
        if(q.x>26&&q.x<414&&q.y>68&&q.y<385){
            Color c=mix(0x14233BFFu,q.color,clamp(q.life*12,0,255));
            int k=q.life>25?2:1;g.rect(int(q.x)-k,int(q.y)-k,k*2+1,k*2+1,c);
        }
    }
    panel(g);
    button(g,244,400,162,56,"RESET",muted);
    button(g,414,400,162,56,"HINT",violet,!s.won);
    button(g,584,400,192,56,"NEXT",aqua,s.won);
}
