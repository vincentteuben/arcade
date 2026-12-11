#include "common.h"
namespace {
using namespace arcade_game;
constexpr int left=20, top=48, cell=42, width=760;
struct State {int x=400,row=7,tick=0,lives=3,score=0,delay=0;bool home[5]={};} s;
int speed(int row){return row%2?2:-2;}
int wrap(int x){while(x<-140)x+=900;while(x>=760)x-=900;return x;}
int object(int row,int i){return left+wrap(i*225+row*71+s.tick*speed(row));}
void spawn(){s.x=400;s.row=7;s.delay=12;}
void die(){--s.lives;spawn();}
}
void reset_frogger(){s=State{};}
void frogger(raith::Game& g){
    using namespace arcade_game;
    int d=direction(g);
    if(s.lives>0&&s.score<5){
        ++s.tick;if(s.delay>0)--s.delay;
        if(d>=0&&!s.delay){
            if(d==0)s.x-=38;if(d==3)s.x+=38;if(d==1)--s.row;if(d==2)++s.row;
            s.x=clamp(s.x,35,765);s.row=clamp(s.row,0,7);s.delay=11;
        }
        if(s.row==0){
            int h=clamp((s.x-20)/152,0,4);
            if(absval(s.x-(96+152*h))<35&&!s.home[h]){s.home[h]=true;++s.score;spawn();}else die();
        }else if(s.row==1||s.row==2){
            bool on=false;for(int i=0;i<4;++i){int x=object(s.row,i);if(s.x>=x+6&&s.x<x+130){on=true;break;}}
            if(on){s.x+=speed(s.row);if(s.x<35||s.x>765)die();}else die();
        }else if(s.row>=4&&s.row<=6){
            for(int i=0;i<4;++i){int x=object(s.row,i);if(overlap(s.x-10,0,20,1,x,0,76,1)){die();break;}}
        }
    }else if(d>=0){reset_frogger();}
    g.clear(black);center(g,400,31,"FROGGER",26,green);g.text(25,31,"LIVES",20);number(g,100,31,s.lives);g.text(630,31,"HOME",20);number(g,714,31,s.score);
    for(int row=0;row<8;++row){
        int y=top+row*cell;
        Color bg=row==1||row==2?0x123C80FFu:row==0||row==3||row==7?0x174B29FFu:0x242A35FFu;
        g.rect(left,y,width,cell,bg);
        if(row==0){for(int i=0;i<5;++i){int x=96+i*152;g.rect(x-34,y+5,68,32,black);if(s.home[i])disk(g,x,y+21,12,green);}}
        if(row==1||row==2|| (row>=4&&row<=6)){
            bool log=row<=2;int w=log?136:76;
            for(int i=0;i<4;++i){
                int x=object(row,i),a=clamp(x,left,left+width),b=clamp(x+w,left,left+width);
                if(b>a){g.rect(a,y+6,b-a,30,log?0xB57938FFu:row==5?yellow:red);
                if(!log&&b-a>30){g.rect(a+12,y+10,b-a-24,8,blue);g.rect(a+5,y+32,9,5,black);g.rect(b-14,y+32,9,5,black);}}
            }
        }
    }
    int y=top+s.row*cell+21;
    disk(g,s.x,y,12,green);g.rect(s.x-17,y-5,34,10,green);disk(g,s.x-6,y-9,3,white);disk(g,s.x+6,y-9,3,white);
    if(!s.lives||s.score==5){g.rect(190,166,420,82,black);center(g,400,202,s.score==5?"ALL FROGS HOME!":"GAME OVER",29,yellow);center(g,400,232,"TOUCH A DIRECTION TO RESTART",18);}
    directions(g,d);
}
