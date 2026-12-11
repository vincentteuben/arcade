#pragma once
#include "games.h"

namespace arcade_game {
using raith::Color;
using raith::Game;
constexpr Color white=raith::White, black=raith::Black, green=0x40EF80FFu,
    yellow=0xFFD800FFu, red=0xFF5050FFu, blue=0x306CFFFFu, gray=0x687A8AFFu;
inline int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
inline int absval(int x){return x<0?-x:x;}
inline bool overlap(int x,int y,int w,int h,int a,int b,int c,int d){
    return x<a+c&&x+w>a&&y<b+d&&y+h>b;
}
inline bool touch(Game& g,int x,int y,int w,int h){
    Touch::Contact p[10]; auto n=g.touch().get(p,10);
    for(unsigned i=0;i<n;++i)if(overlap(p[i].x,p[i].y,1,1,x,y,w,h))return true;
    return false;
}
inline void center(Game& g,int x,int y,const char* s,int size,Color c=white){
    g.text(x-g.text_width(s,size)/2,y,s,size,c);
}
inline void number(Game& g,int x,int y,int v,Color c=white){
    char s[12];int i=11;s[i]=0;unsigned n=v<0?0u:unsigned(v);
    do{s[--i]=char('0'+n%10);n/=10;}while(n&&i);
    g.text(x,y,s+i,24,c);
}
inline void key(Game& g,int x,int w,const char* s,bool down){
    g.rect(x,400,w,56,down?green:gray);
    g.rect(x+2,402,w-4,52,down?0x205832FFu:0x10201EFFu);
    center(g,x+w/2,437,s,22);
}
inline int direction(Game& g){
    for(int i=0;i<4;++i)if(touch(g,244+i*134,400,128,56))return i;
    return -1;
}
inline void directions(Game& g,int d){
    const char* names[]={"LEFT","UP","DOWN","RIGHT"};
    for(int i=0;i<4;++i)key(g,244+i*134,128,names[i],d==i);
}
inline void disk(Game& g,int x,int y,int r,Color color){
    for(int j=-r;j<=r;++j){int i=r;while(i*i+j*j>r*r)--i;g.rect(x-i,y+j,2*i+1,1,color);}
}
}
