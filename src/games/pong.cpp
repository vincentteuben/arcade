#include "common.h"
namespace {
using namespace arcade_game;
struct State {int player=210,cpu=210,x=400,y=214,vx=5,vy=3,a=0,b=0,wait=45;} s;
void serve(int dir){s.x=400;s.y=214;s.vx=dir*5;s.vy=(s.a+s.b)%2?3:-3;s.wait=45;}
}
void reset_pong(){s=State{};}
void pong(raith::Game& g){
    using namespace arcade_game;
    bool up=touch(g,244,400,260,56),down=touch(g,512,400,264,56);
    Touch::Contact p[10];auto n=g.touch().get(p,10);
    for(unsigned i=0;i<n;++i)if(p[i].x<400&&p[i].y>=48&&p[i].y<386)s.player=p[i].y-34;
    if(up)s.player-=6;if(down)s.player+=6;
    s.player=clamp(s.player,48,316);
    s.cpu+=clamp(s.y-(s.cpu+34),-3,3);s.cpu=clamp(s.cpu,48,316);
    if(s.a<7&&s.b<7){
        if(s.wait)--s.wait;else{
            s.x+=s.vx;s.y+=s.vy;
            if(s.y<54||s.y>380){s.y=clamp(s.y,54,380);s.vy=-s.vy;}
            if(s.vx<0&&s.x<=43&&s.x>=28&&s.y>=s.player-5&&s.y<=s.player+73){
                s.x=44;s.vx=clamp(-s.vx+1,5,11);s.vy=clamp((s.y-s.player-34)/6,-6,6);if(!s.vy)s.vy=1;
            }
            if(s.vx>0&&s.x>=757&&s.x<=772&&s.y>=s.cpu-5&&s.y<=s.cpu+73){
                s.x=756;s.vx=-clamp(s.vx+1,5,11);s.vy=clamp((s.y-s.cpu-34)/6,-6,6);if(!s.vy)s.vy=-1;
            }
            if(s.x<0){++s.b;serve(1);}if(s.x>800){++s.a;serve(-1);}
        }
    }else if(up||down){reset_pong();}
    g.clear(black);center(g,400,31,"PONG",26,green);number(g,318,32,s.a);number(g,458,32,s.b);
    g.rect(20,46,760,2,gray);g.rect(20,386,760,2,gray);
    for(int y=54;y<382;y+=20)g.rect(398,y,4,10,gray);
    g.rect(30,s.player,10,68,white);g.rect(760,s.cpu,10,68,white);g.rect(s.x-5,s.y-5,10,10,yellow);
    if(s.a>=7||s.b>=7){center(g,400,195,s.a>=7?"YOU WIN!":"CPU WINS",36,yellow);center(g,400,232,"TOUCH UP OR DOWN TO RESTART",19);}
    key(g,244,260,"UP",up);key(g,512,264,"DOWN",down);
}
