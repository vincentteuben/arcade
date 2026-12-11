#include "common.h"
namespace {
using namespace arcade_game;
struct Shot{int x=0,y=0;bool active=false;};
struct State{
    int ship=400,ax=108,ay=60,dir=1,tick=0,cool=0,lives=3,score=0,wave=1;
    bool alien[4][9];bool shield[4][4][8];Shot bullet[5],enemy[4];
} s;
int alien_x(int c){return s.ax+c*58;}int alien_y(int r){return s.ay+r*36;}
void wave(){
    s.ax=108;s.ay=60;s.dir=1;s.cool=0;
    for(auto& row:s.alien)for(auto& a:row)a=true;
    for(auto& bunker:s.shield)for(int y=0;y<4;++y)for(int x=0;x<8;++x)bunker[y][x]=!(y>=2&&x>=3&&x<=4);
    for(auto& b:s.bullet)b.active=false;for(auto& b:s.enemy)b.active=false;
}
bool bunker_hit(Shot& b){
    for(int i=0;i<4;++i)for(int y=0;y<4;++y)for(int x=0;x<8;++x){
        if(s.shield[i][y][x]&&overlap(b.x-2,b.y,4,10,110+i*180+x*8,290+y*8,8,8)){s.shield[i][y][x]=false;b.active=false;return true;}
    }return false;
}
}
void reset_space_invaders(){s=State{};wave();}
void space_invaders(raith::Game& g){
    using namespace arcade_game;
    bool l=touch(g,244,400,166,56),r=touch(g,416,400,166,56),fire=touch(g,588,400,188,56);
    Touch::Contact p[10];auto n=g.touch().get(p,10);
    for(unsigned i=0;i<n;++i)if(p[i].y>=325&&p[i].y<386){s.ship=p[i].x;fire=true;}
    if(s.lives>0){
        ++s.tick;if(l)s.ship-=6;if(r)s.ship+=6;s.ship=clamp(s.ship,35,765);
        if(s.cool)--s.cool;if(fire&&!s.cool){for(auto& b:s.bullet)if(!b.active){b={s.ship,348,true};s.cool=15;break;}}
        int count=0,minx=800,maxx=0,maxy=0;
        for(int y=0;y<4;++y)for(int x=0;x<9;++x)if(s.alien[y][x]){++count;minx=clamp(alien_x(x),0,minx);if(alien_x(x)+36>maxx)maxx=alien_x(x)+36;if(alien_y(y)>maxy)maxy=alien_y(y);}
        if(!count){++s.wave;wave();}
        else if(s.tick%clamp(7-count/8-s.wave,1,6)==0){
            if((s.dir>0&&maxx>=768)||(s.dir<0&&minx<=32)){s.dir=-s.dir;s.ay+=13;}else s.ax+=s.dir*3;
        }
        if(maxy+24>=348)s.lives=0;
        if(s.tick%48==0){int c=(s.tick/48*7)%9;for(int i=0;i<9;++i){int k=(c+i)%9;bool done=false;for(int y=3;y>=0;--y)if(s.alien[y][k]){for(auto& b:s.enemy)if(!b.active){b={alien_x(k)+18,alien_y(y)+24,true};break;}done=true;break;}if(done)break;}}
        for(auto& b:s.bullet)if(b.active){
            b.y-=7;if(b.y<48){b.active=false;continue;}if(bunker_hit(b))continue;
            for(int y=0;y<4&&b.active;++y)for(int x=0;x<9&&b.active;++x)if(s.alien[y][x]&&overlap(b.x-2,b.y,4,10,alien_x(x),alien_y(y),36,24)){s.alien[y][x]=false;b.active=false;s.score+=10*(4-y);}
        }
        for(auto& b:s.enemy)if(b.active){b.y+=4;if(b.y>386){b.active=false;continue;}if(bunker_hit(b))continue;
            if(overlap(b.x-2,b.y,4,10,s.ship-20,353,40,20)){b.active=false;if(s.lives>0)--s.lives;}
        }
    }else if(fire){reset_space_invaders();}
    g.clear(black);center(g,400,31,"SPACE INVADERS",26,green);g.text(25,31,"SCORE",20);number(g,110,31,s.score);g.text(650,31,"LIVES",20);number(g,730,31,s.lives);
    const Color colors[]={red,yellow,green,0x40D8FFFFu};
    for(int y=0;y<4;++y)for(int x=0;x<9;++x)if(s.alien[y][x]){
        int a=alien_x(x),b=alien_y(y);Color c=colors[y];
        g.rect(a+8,b,20,5,c);g.rect(a+4,b+5,28,5,c);g.rect(a,b+10,36,9,c);g.rect(a+4,b+19,7,5,c);g.rect(a+25,b+19,7,5,c);
        g.rect(a+8,b+10,5,5,black);g.rect(a+23,b+10,5,5,black);
    }
    for(int i=0;i<4;++i)for(int y=0;y<4;++y)for(int x=0;x<8;++x)if(s.shield[i][y][x])g.rect(110+i*180+x*8,290+y*8,8,8,green);
    for(auto& b:s.bullet)if(b.active)g.rect(b.x-2,b.y,4,10,white);
    for(auto& b:s.enemy)if(b.active)g.rect(b.x-2,b.y,4,10,red);
    g.rect(s.ship-20,360,40,13,green);g.rect(s.ship-13,355,26,5,green);g.rect(s.ship-3,348,6,7,green);g.rect(20,386,760,2,green);
    if(!s.lives){g.rect(190,170,420,78,black);center(g,400,204,"GAME OVER",34,yellow);center(g,400,232,"TOUCH FIRE TO RESTART",19);}
    key(g,244,166,"LEFT",l);key(g,416,166,"RIGHT",r);key(g,588,188,"FIRE",fire);
}
