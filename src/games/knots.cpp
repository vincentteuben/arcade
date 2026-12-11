// KNOTS - Marielle edition. Original RAITH rope-untangling puzzle.
#include "common.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <algorithm>

namespace {
using namespace arcade_game;
constexpr int cols=7, rows=5, cells=cols*rows, pitch=62, bx=48, by=94, maxRopes=12;
constexpr Color bg=0xEDE5D5FFu, paper=0xFFF9EBFFu, ink=0x40352FFFu,
    muted=0x82766AFFu, hole=0xD6CDBDFFu, gold=0xE5A644FFu, teal=0x267D73FFu;
constexpr Color colors[]={0xD78A39FFu,0x96603BFFu,0x329C91FFu,0xBD6055FFu,
    0x7B82BDFFu,0xC5A044FFu,0x698E4EFFu,0xB45E93FFu};
struct Point {int x,y;};
struct Rope {int a,b,home; bool locked;};
struct State {
    Rope ropes[maxRopes]{};
    int count=0,level=1,moves=0,selected=-1,drag=-1,px=0,py=0;
    int crossings=0,hintEnd=-1,hintCell=-1;
    unsigned tick=0; uint32_t rng=1;
    bool held=true,won=false;
} s;
Point pos(int i){return {bx+(i%cols)*pitch,by+(i/cols)*pitch};}
uint32_t random(){s.rng^=s.rng<<13;s.rng^=s.rng>>17;s.rng^=s.rng<<5;return s.rng;}
int& endpoint(int e){return e%2?s.ropes[e/2].b:s.ropes[e/2].a;}
bool fixed(int e){return e%2==0&&s.ropes[e/2].locked;}
int occupied(int c){for(int e=0;e<2*s.count;++e)if(endpoint(e)==c)return e;return -1;}
int nearest(int x,int y,int radius){
    int best=-1,d=radius*radius+1;
    for(int i=0;i<cells;++i){auto p=pos(i);int q=(p.x-x)*(p.x-x)+(p.y-y)*(p.y-y);
        if(q<d){best=i;d=q;}}
    return best;
}
int cross(Point a,Point b,Point c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
bool on(Point a,Point b,Point c){
    return cross(a,b,c)==0&&c.x>=std::min(a.x,b.x)&&c.x<=std::max(a.x,b.x)&&
        c.y>=std::min(a.y,b.y)&&c.y<=std::max(a.y,b.y);
}
bool intersects(Point a,Point b,Point c,Point d){
    int p=cross(a,b,c),q=cross(a,b,d),r=cross(c,d,a),t=cross(c,d,b);
    return ((p>0&&q<0)||(p<0&&q>0))&&((r>0&&t<0)||(r<0&&t>0))
        ||on(a,b,c)||on(a,b,d)||on(c,d,a)||on(c,d,b);
}
int conflicts(){
    int n=0;
    for(int i=0;i<s.count;++i)for(int j=i+1;j<s.count;++j){
        auto a=s.ropes[i],b=s.ropes[j];
        if(intersects(pos(a.a),pos(a.b),pos(b.a),pos(b.b)))++n;
    }
    return n;
}
int goal(int e){return s.ropes[e/2].home+(e%2);}
void evaluate(){s.crossings=conflicts();s.won=s.crossings==0;}
void start(int level){
    s=State{};s.level=level;s.count=std::min(maxRopes,4+(level-1)/2);
    s.rng=0x51A7D389u^(uint32_t(level)*0x9E3779B9u);if(!s.rng)s.rng=1;
    // Fifteen disjoint adjacent pairs form a known, intersection-free solution.
    int slots[15];for(int i=0;i<15;++i)slots[i]=i;
    for(int i=14;i>0;--i)std::swap(slots[i],slots[random()%unsigned(i+1)]);
    for(int i=0;i<s.count;++i){int k=slots[i],a=(k/3)*cols+(k%3)*2;
        s.ropes[i]={a,a+1,a,(i%3)==0};}
    // Legal moves into vacant holes scramble the solution; all are reversible.
    for(int tries=0;tries<32;++tries){
        for(int k=0;k<12+s.count*4;++k){
            int e=int(random()%unsigned(s.count*2)),c=int(random()%cells);
            if(!fixed(e)&&occupied(c)<0)endpoint(e)=c;
        }
        if(conflicts()>0)break;
    }
    // Guaranteed crossed fallback, with free holes and two movable ends.
    if(!conflicts()){
        for(int i=0;i<s.count;++i){endpoint(2*i)=goal(2*i);endpoint(2*i+1)=goal(2*i+1);}
        bool done=false;
        for(int e=0;e<2*s.count&&!done;++e)if(!fixed(e)){
            int old=endpoint(e);
            for(int c=0;c<cells;++c)if(occupied(c)<0){
                endpoint(e)=c;if(conflicts()){done=true;break;}endpoint(e)=old;
            }
        }
        if(!done)for(int i=0;i<s.count&&!done;++i)for(int j=i+1;j<s.count&&!done;++j){
            std::swap(endpoint(2*i+1),endpoint(2*j+1));
            if(conflicts())done=true;else std::swap(endpoint(2*i+1),endpoint(2*j+1));
        }
    }
    evaluate();
}
void move(int e,int c){
    if(e<0||c<0||fixed(e)||s.won||occupied(c)>=0)return;
    endpoint(e)=c;++s.moves;s.selected=s.drag=s.hintEnd=s.hintCell=-1;evaluate();
}
void hint(){
    s.hintEnd=s.hintCell=-1;
    if(s.won)return;
    // Prefer a free home. If all wrong homes are occupied, break a cycle
    // by parking one wrong movable end in a spare hole.
    int wrong=-1;
    for(int e=0;e<s.count*2;++e)if(!fixed(e)&&endpoint(e)!=goal(e)){
        wrong=e;
        if(occupied(goal(e))<0){s.hintEnd=e;s.hintCell=goal(e);return;}
    }
    if(wrong>=0)for(int c=0;c<cells;++c)if(occupied(c)<0){
        s.hintEnd=wrong;s.hintCell=c;return;}
}
Color mix(Color a,Color b,int t){
    unsigned v=255;for(int k=8;k<=24;k+=8)v|=((((a>>k)&255)*(255-t)+((b>>k)&255)*t)/255)<<k;return v;
}
void roundbox(Game& g,int x,int y,int w,int h,int r,Color c){
    g.rect(x,y+r,w,h-2*r,c);
    for(int j=0;j<r;++j){int k=int(std::sqrt(float(r*r-(r-j-1)*(r-j-1))));
        g.rect(x+r-k,y+j,w-2*(r-k),1,c);g.rect(x+r-k,y+h-1-j,w-2*(r-k),1,c);}
}
// Round thick segment, scan-converted as a quadrilateral with disk caps.
void stroke(Game& g,Point a,Point b,int r,Color c){
    float dx=float(b.x-a.x),dy=float(b.y-a.y),len=std::sqrt(dx*dx+dy*dy);
    if(len<0.1f){disk(g,a.x,a.y,r,c);return;}
    float nx=-dy*r/len,ny=dx*r/len;
    float x[4]={a.x+nx,b.x+nx,b.x-nx,a.x-nx};
    float y[4]={a.y+ny,b.y+ny,b.y-ny,a.y-ny};
    int lo=int(std::floor(*std::min_element(y,y+4))),hi=int(std::ceil(*std::max_element(y,y+4)));
    for(int row=lo;row<=hi;++row){
        float left=10000,right=-10000,scan=row+0.5f;
        for(int i=0;i<4;++i){int j=(i+1)%4;
            if((y[i]<=scan&&scan<y[j])||(y[j]<=scan&&scan<y[i])){
                float at=x[i]+(x[j]-x[i])*(scan-y[i])/(y[j]-y[i]);
                left=std::min(left,at);right=std::max(right,at);
            }}
        int l=int(std::ceil(left)),h=int(std::floor(right));if(h>=l)g.rect(l,row,h-l+1,1,c);
    }
    disk(g,a.x,a.y,r,c);disk(g,b.x,b.y,r,c);
}
Point actual(int e){return s.drag==e?Point{clamp(s.px,24,444),clamp(s.py,73,366)}:pos(endpoint(e));}
void cord(Game& g,int i){
    Point a=actual(i*2),b=actual(i*2+1);Color c=colors[i%8];
    float dx=float(b.x-a.x),dy=float(b.y-a.y),len=std::sqrt(dx*dx+dy*dy);
    stroke(g,{a.x+2,a.y+3},{b.x+2,b.y+3},7,0xBFB1A0FFu);
    stroke(g,a,b,6,mix(c,ink,170));stroke(g,a,b,4,c);
    stroke(g,{a.x,a.y-1},{b.x,b.y-1},2,mix(c,paper,70));
    if(len>12){float ux=dx/len,uy=dy/len,nx=-uy,ny=ux;
        for(float t=9;t<len-7;t+=11){
            Point p{int(a.x+ux*(t-2)+nx*3),int(a.y+uy*(t-2)+ny*3)};
            Point q{int(a.x+ux*(t+2)-nx*3),int(a.y+uy*(t+2)-ny*3)};
            stroke(g,p,q,1,mix(c,ink,100));
        }}
}
void peg(Game& g,int e){
    Point p=actual(e);Color c=colors[(e/2)%8];
    if(e==s.selected||e==s.hintEnd)disk(g,p.x,p.y,18,e==s.hintEnd?teal:gold);
    disk(g,p.x+2,p.y+3,14,0xBFB1A0FFu);
    disk(g,p.x,p.y,14,ink);
    disk(g,p.x,p.y,12,fixed(e)?0x687777FFu:mix(c,ink,45));
    disk(g,p.x,p.y-1,8,fixed(e)?0xAAB4ABFFu:c);
    disk(g,p.x-3,p.y-4,3,mix(c,paper,155));
    if(fixed(e)){g.rect(p.x-5,p.y-1,11,7,ink);g.rect(p.x-4,p.y-5,9,5,ink);
        g.rect(p.x-2,p.y-4,5,4,0xAAB4ABFFu);g.rect(p.x,p.y+1,2,3,paper);}
}
void button(Game& g,int x,int w,const char* name,bool enabled=true){
    roundbox(g,x,400,w,56,10,enabled?teal:hole);
    center(g,x+w/2,437,name,22,enabled?paper:muted);
}
void input(Game& g){
    Touch::Contact p[10];auto count=g.touch().get(p,10);
    if(count){
        int x=p[0].x,y=p[0].y;
        if(!s.held){
            if(y>=400&&y<456){
                if(x>=244&&x<406)start(s.level);
                else if(x>=414&&x<576)hint();
                else if(x>=584&&x<776&&s.won)start(s.level+1);
            }else if(!s.won){
                int c=nearest(x,y,23),e=c<0?-1:occupied(c);
                if(e>=0&&!fixed(e)){s.selected=e;s.drag=e;}
                else if(c>=0&&e<0&&s.selected>=0)s.drag=s.selected;
                else s.selected=-1;
            }
        }
        s.px=x;s.py=y;
    }else if(s.held&&s.drag>=0){
        int e=s.drag,c=nearest(s.px,s.py,29);s.drag=-1;
        if(c>=0&&occupied(c)<0)move(e,c);
    }
    s.held=count!=0;
}
}
void reset_knots(){start(1);}
void knots(raith::Game& g){
    input(g);++s.tick;
    g.clear(bg);
    g.text(26,41,"K N O T S",37,ink);
    g.text(490,26,"MARIELLE EDITION",19,teal);
    g.text(490,48,"THE ROPE PUZZLE",15,muted);
    g.rect(25,58,750,2,0xC9B89FFFu);
    roundbox(g,23,70,435,307,16,0xCDBFAAFFu);
    roundbox(g,25,72,431,303,15,paper);
    for(int i=0;i<cells;++i){Point p=pos(i);
        disk(g,p.x,p.y,15,0xC6BCACFFu);disk(g,p.x,p.y+1,12,hole);
        disk(g,p.x,p.y+2,8,0xE5DCCBFFu);
        if(i==s.hintCell){disk(g,p.x,p.y,16,teal);disk(g,p.x,p.y,10,paper);}
    }
    // Draw the selected rope last, so it visibly slides over the others.
    int top=s.drag<0?-1:s.drag/2;
    for(int i=0;i<s.count;++i)if(i!=top)cord(g,i);
    if(top>=0)cord(g,top);
    for(int e=0;e<s.count*2;++e)if(e!=s.drag)peg(g,e);
    if(s.drag>=0)peg(g,s.drag);
    roundbox(g,475,72,301,303,15,paper);
    char label[48];
    g.text(494,105,"LEVEL",16,muted);
    std::snprintf(label,sizeof(label),"%03d",s.level);g.text(494,144,label,38,ink);
    g.text(640,105,"MOVES",16,muted);
    std::snprintf(label,sizeof(label),"%d",s.moves);g.text(640,144,label,32,ink);
    g.rect(495,158,260,1,hole);
    g.text(494,185,"TANGLED PAIRS",16,muted);
    std::snprintf(label,sizeof(label),"%d",s.crossings);g.text(494,233,label,44,s.won?teal:0xA85B38FFu);
    g.text(586,222,s.won?"ALL CLEAR":"TO UNTANGLE",15,muted);
    roundbox(g,494,249,262,12,6,hole);
    int total=s.count*(s.count-1)/2;
    int w=262*(total-s.crossings)/total;if(w>0)roundbox(g,494,249,w,12,std::min(6,w/2),teal);
    roundbox(g,490,278,271,80,10,s.won?0xD4E8D8FFu:0xEEE4D2FFu);
    if(s.won){center(g,625,309,"BEAUTIFULLY UNTANGLED!",16,teal);center(g,625,336,"NEXT LEVEL IS READY",15,ink);}
    else if(s.hintEnd>=0){center(g,625,309,"FOLLOW THE GREEN RINGS",15,teal);center(g,625,336,"MOVE PIN TO EMPTY HOLE",15,ink);}
    else {center(g,625,309,"DRAG A PIN TO A FREE HOLE",14,ink);center(g,625,336,"LOCKED PINS STAY IN PLACE",13,muted);}
    button(g,244,162,"RESET");button(g,414,162,"HINT",!s.won);button(g,584,192,"NEXT",s.won);
}
