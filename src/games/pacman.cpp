#include "common.h"
namespace {
using namespace arcade_game;
constexpr int cols=19,rows=11,cell=30,ox=115,oy=48;
constexpr const char* maze[rows]={
    "###################",
    "#o......#........o#",
    "#.###.#.#.#.#####.#",
    "#.....#...#.......#",
    "###.#.#####.#.#.###",
    "#...#.......#.#...#",
    "#.#.#.##.##.#.#.#.#",
    "#.#...#...#...#.#.#",
    "#.###.#.#.#.###.#.#",
    "#o......#........o#",
    "###################"
};
constexpr int dx[]={-1,0,0,1},dy[]={0,-1,1,0};
struct Ghost {int x,y,d;};
struct State {char map[rows][cols];int x=1,y=5,d=3,want=3,tick=0,power=0,lives=3,score=0,left=0;Ghost ghost[3];} s;
bool open(int x,int y){return x>=0&&y>=0&&x<cols&&y<rows&&maze[y][x]!='#';}
void positions(){s.x=1;s.y=5;s.d=s.want=3;s.ghost[0]={17,1,0};s.ghost[1]={17,9,0};s.ghost[2]={9,5,0};s.power=0;}
void collide(){for(int i=0;i<3;++i)if(s.x==s.ghost[i].x&&s.y==s.ghost[i].y){
    if(s.power){s.score+=200;s.ghost[i]={17,i==1?9:1,0};}else{--s.lives;positions();return;}
}}
void move_ghost(Ghost& a,int i){
    // Greedy chase with occasional turns; frightened ghosts try to move away.
    int best=-1,value=999;
    for(int d=0;d<4;++d)if(open(a.x+dx[d],a.y+dy[d])){
        int dist=absval(a.x+dx[d]-s.x)+absval(a.y+dy[d]-s.y);
        if(s.power)dist=-dist;
        int cost=dist*4+((d+s.tick/7+i*3)%4)+(d==3-a.d?12:0);
        if(cost<value){value=cost;best=d;}
    }
    if(best>=0){a.d=best;a.x+=dx[best];a.y+=dy[best];}
}
}
void reset_pacman(){
    s=State{};for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){s.map[y][x]=maze[y][x];if(s.map[y][x]=='.'||s.map[y][x]=='o')++s.left;}
    positions();
}
void pacman(raith::Game& g){
    using namespace arcade_game;
    int d=direction(g);
    if(s.lives&&s.left){
        if(d>=0)s.want=d;
        ++s.tick;if(s.power)--s.power;
        if(s.tick%8==0){
            if(open(s.x+dx[s.want],s.y+dy[s.want]))s.d=s.want;
            if(open(s.x+dx[s.d],s.y+dy[s.d])){s.x+=dx[s.d];s.y+=dy[s.d];}
            char& c=s.map[s.y][s.x];if(c=='.'||c=='o'){s.score+=c=='o'?50:10;if(c=='o')s.power=360;--s.left;c=' ';}
            collide();
        }
        if(s.tick%12==0&&s.lives){for(int i=0;i<3;++i)move_ghost(s.ghost[i],i);collide();}
    }else if(d>=0){reset_pacman();}
    g.clear(black);center(g,400,31,"PAC-MAN",26,yellow);g.text(25,31,"SCORE",20);number(g,110,31,s.score);g.text(650,31,"LIVES",20);number(g,730,31,s.lives);
    for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){
        int a=ox+x*cell,b=oy+y*cell;char c=s.map[y][x];
        if(c=='#'){g.rect(a+1,b+1,28,28,blue);g.rect(a+4,b+4,22,22,0x102B70FFu);}
        else if(c=='.'||c=='o')disk(g,a+15,b+15,c=='o'?6:2,yellow);
    }
    int x=ox+s.x*cell+15,y=oy+s.y*cell+15;disk(g,x,y,13,yellow);
    if(s.tick%16<8)for(int k=1;k<=12;++k){int a=x+dx[s.d]*k,b=y+dy[s.d]*k;if(dx[s.d])g.rect(a,b-k/2,1,k+1,black);else g.rect(a-k/2,b,k+1,1,black);}
    const Color colors[]={red,0xFF82D8FFu,0x40E0FFFFu};
    for(int i=0;i<3;++i){int a=ox+s.ghost[i].x*cell+15,b=oy+s.ghost[i].y*cell+15;Color c=s.power?blue:colors[i];
        disk(g,a,b-3,12,c);g.rect(a-12,b-3,25,15,c);g.rect(a-10,b+10,6,5,c);g.rect(a+5,b+10,6,5,c);disk(g,a-5,b-3,4,white);disk(g,a+5,b-3,4,white);}
    if(!s.lives||!s.left){g.rect(180,165,440,84,black);center(g,400,202,s.lives?"MAZE CLEARED!":"GAME OVER",30,yellow);center(g,400,232,"TOUCH A DIRECTION TO RESTART",18);}
    directions(g,d);
}
