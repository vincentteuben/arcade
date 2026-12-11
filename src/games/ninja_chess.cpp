#include "common.h"
#include "ninja_chess_rules.h"
#include <initializer_list>

namespace {
using namespace arcade_game;
using namespace ninja_rules;
constexpr int BX=236,BY=32,S=52;
constexpr Color bg=0x141C2DFFu, gold=0xF5C96BFFu, light=0xD5B58DFFu,
    dark=0x677E7CFFu, teal=0x73F5C7FFu, coral=0xF87568FFu, cream=0xFFF0CFFFu;
struct State {
    Position p=initial();
    int selected=-1,from=-1,to=-1,promotion=-1,result=0,delay=0;
    bool cpu=true,armed=false,held=false;
    uint64_t history[128]{};
    int count=0;
    unsigned tick=0;
} s;
void start(bool cpu){
    s=State{};s.cpu=cpu;s.history[s.count++]=hash(s.p);
}
void play(Move m){
    s.p=apply(s.p,m);s.from=m.a;s.to=m.b;s.selected=-1;s.promotion=-1;
    if(!s.p.half)s.count=0;
    if(s.count<128)s.history[s.count++]=hash(s.p);
    auto list=moves(s.p);
    if(!list.n)s.result=check(s.p,s.p.turn)?-s.p.turn:2;
    else if(insufficient(s.p)||s.p.half>=100)s.result=2;
    else{
        int repeat=0;const auto h=hash(s.p);
        for(int i=0;i<s.count;++i)if(s.history[i]==h)++repeat;
        if(repeat>=3)s.result=2;
    }
    s.delay=12;
}
void touch_board(int x,int y){
    if(x>=24&&x<220&&y>=150&&y<192){start(true);s.armed=true;s.held=true;return;}
    if(x>=24&&x<220&&y>=198&&y<240){start(false);s.armed=true;s.held=true;return;}
    if(s.result||(s.cpu&&s.p.turn<0))return;
    if(s.promotion>=0){
        if(x>=664&&x<788&&y>=116&&y<324){
            int types[]={Q,R,B,N};int i=(y-116)/52;
            play({s.selected,s.promotion,types[i]});
        }
        return;
    }
    if(x<BX||x>=BX+8*S||y<BY||y>=BY+8*S)return;
    int sq=(y-BY)/S*8+(x-BX)/S;
    if(s.p.b[sq]*s.p.turn>0){s.selected=s.selected==sq?-1:sq;return;}
    if(s.selected>=0&&legal(s.p,{s.selected,sq,Q})){
        if(ninja_rules::abs(s.p.b[s.selected])==P&&(sq/8==0||sq/8==7))s.promotion=sq;
        else play({s.selected,sq,Q});
    }else s.selected=-1;
}
void box(Game& g,int x,int y,int w,int h,Color c){
    g.rect(x,y,w,h,c);g.rect(x+2,y+2,w-4,h-4,bg);
}
void label(Game& g,int x,int y,const char* text,int size,Color c=cream){center(g,x,y,text,size,c);}
void button(Game& g,int y,const char* text,bool active){
    box(g,24,y,196,42,active?teal:0x536477FFu);label(g,122,y+28,text,20,active?teal:cream);
}
void dojo(Game& g){
    g.clear(bg);
    for(int i=0;i<12;++i){
        unsigned k=i*2;
        g.rect(0,i*40,800,40,((20+k)<<24)|((27+k)<<16)|((44+k)<<8)|255u);
    }
    // Red timber, golden tiled roofs, hanging lanterns and masonry.
    g.rect(8,0,9,480,0x923D3CFFu);g.rect(783,0,9,480,0x923D3CFFu);
    g.rect(0,0,800,7,0xBB5344FFu);g.rect(0,7,800,4,gold);
    for(int i=0;i<8;++i)g.rect(i*100,12,74,4,0x794B45FFu);
    for(int x: {34,744}){
        g.rect(x+8,15,2,16,gold);
        g.rect(x,30,18,24,0xD4493BFFu);
        g.rect(x+4,33,10,18,0xF7964DFFu);
        g.rect(x+2,29,14,3,gold);g.rect(x+2,54,14,3,gold);
    }
    for(int i=0;i<5;++i){
        g.rect(18,368+i*5,196-i*10,3,0x513E47FFu);
        g.rect(664,368+i*5,122-i*10,3,0x513E47FFu);
    }
}
// Original blocky ninja pieces. Distinct silhouettes, eye masks and
// rank emblems preserve chess readability even on the smallest target.
void piece(Game& g,int x,int y,int v){
    if(!v)return;
    int t=ninja_rules::abs(v);
    Color body=v>0?0xF1E4C6FFu:0x263244FFu;
    Color shade=v>0?0xA99B86FFu:0x111924FFu;
    Color edge=v>0?0x634C47FFu:0xD7E2DDFFu;
    Color accent=v>0?0xD85640FFu:0x4DBCB5FFu;
    Color eye=v>0?0x282534FFu:0xFFF0B4FFu;
    g.rect(x+9,y+43,34,4,0x343B40FFu);
    g.rect(x+8,y+40,36,3,edge);g.rect(x+10,y+38,32,3,body);
    g.rect(x+15,y+25,22,13,edge);g.rect(x+16,y+25,20,12,body);
    g.rect(x+16,y+30,20,3,shade);
    g.rect(x+20,y+33,12,4,accent);
    g.rect(x+12,y+13,28,14,edge);
    g.rect(x+14,y+11,24,16,body);
    g.rect(x+17,y+9,18,4,body);
    g.rect(x+15,y+15,22,7,shade);
    g.rect(x+17,y+16,18,5,accent);
    g.rect(x+19,y+17,4,2,eye);g.rect(x+29,y+17,4,2,eye);
    g.rect(x+14,y+23,24,3,body);
    g.rect(x+37,y+22,5,3,accent);g.rect(x+40,y+25,4,3,accent);
    if(t==R){
        // Castle helmet, three crenellations.
        g.rect(x+11,y+7,30,5,edge);
        for(int j=0;j<3;++j)g.rect(x+11+j*11,y+3,8,7,accent);
    }else if(t==N){
        // Horse crest and asymmetric head profile.
        g.rect(x+27,y+4,10,8,accent);g.rect(x+35,y+7,5,12,edge);
        g.rect(x+8,y+15,9,9,body);g.rect(x+8,y+22,12,3,edge);
        g.rect(x+30,y+3,4,4,body);
    }else if(t==B){
        // Diagonal sensei hat.
        for(int j=0;j<6;++j)g.rect(x+24-j*2,y+3+j,4+j*4,1,accent);
        g.rect(x+10,y+9,32,3,edge);g.rect(x+24,y+4,3,5,body);
    }else if(t==Q){
        g.rect(x+13,y+7,26,5,gold);
        for(int j=0;j<3;++j){g.rect(x+14+j*10,y+3,4,5,gold);g.rect(x+15+j*10,y+2,2,2,cream);}
    }else if(t==K){
        g.rect(x+13,y+7,26,5,gold);g.rect(x+24,y+1,4,9,gold);g.rect(x+20,y+3,12,3,gold);
    }else{
        g.rect(x+21,y+6,10,4,accent);
    }
    // Small rank letter as an unambiguous cue.
    const char* names[]={"","P","N","B","R","Q","K"};
    g.text(x+3,y+11,names[t],10,v>0?0x382C36FFu:0xFFFFFFFFu);
}
void bunny(Game& g){
    // Doekie mascot: round head, floppy ears and small blanket.
    Color fur=0xD8BD9BFFu,inner=0xB98480FFu;
    g.rect(69,320,106,38,0xAFA193FFu);
    g.rect(73,324,98,30,0xDBCCB3FFu);
    g.rect(90,332,13,12,0x6E98B1FFu);g.rect(142,339,14,9,inner);
    disk(g,122,302,23,fur);
    g.rect(88,292,14,42,fur);g.rect(142,292,14,42,fur);
    g.rect(92,299,5,28,inner);g.rect(147,299,5,28,inner);
    disk(g,114,300,2,bg);disk(g,130,300,2,bg);
    g.rect(119,306,6,3,inner);g.rect(118,311,8,1,bg);
    label(g,122,379,"DOEKIE",15,gold);
}
void draw(Game& g){
    dojo(g);
    label(g,122,87,"NINJA",36,gold);label(g,122,119,"CHESS",36,cream);
    label(g,122,141,"TIMO EDITION",14,teal);
    button(g,150,"COMPUTER",s.cpu);button(g,198,"2 PLAYERS",!s.cpu);
    label(g,122,261,s.cpu?"YOU PLAY WHITE":"PASS AND PLAY",14,cream);
    bunny(g);
    g.rect(BX-5,BY-5,S*8+10,S*8+10,gold);
    g.rect(BX-2,BY-2,S*8+4,S*8+4,0x503C3BFFu);
    for(int j=0;j<8;++j){
        char row[2]={char('8'-j),0},col[2]={char('a'+j),0};
        g.text(BX-12,BY+j*S+30,row,13,cream);
        g.text(BX+j*S+23,BY+8*S+17,col,13,cream);
    }
    int checked=check(s.p,s.p.turn)?king(s.p,s.p.turn):-1;
    for(int i=0;i<64;++i){
        int x=BX+i%8*S,y=BY+i/8*S;
        Color c=(i/8+i%8)%2?dark:light;
        if(i==s.from||i==s.to)c=0x9BAE68FFu;
        if(i==checked)c=coral;
        if(i==s.selected)c=0xE2B951FFu;
        g.rect(x,y,S,S,c);
        if(i==s.selected){
            g.rect(x,y,S,3,teal);g.rect(x,y+S-3,S,3,teal);
            g.rect(x,y,3,S,teal);g.rect(x+S-3,y,3,S,teal);
        }
        if(s.p.b[i])piece(g,x,y,s.p.b[i]);
        if(s.selected>=0&&!s.result&&legal(s.p,{s.selected,i,Q})){
            if(!s.p.b[i]){disk(g,x+26,y+26,6,0x225D55FFu);disk(g,x+26,y+26,3,teal);}
            else{g.rect(x+2,y+2,9,3,teal);g.rect(x+2,y+2,3,9,teal);g.rect(x+S-11,y+S-5,9,3,teal);}
        }
    }
    box(g,664,65,124,290,0x536477FFu);
    if(s.promotion>=0){
        label(g,726,94,"PROMOTE",16,gold);
        int types[]={Q,R,B,N};const char* names[]={"QUEEN","ROOK","BISHOP","KNIGHT"};
        for(int i=0;i<4;++i){
            box(g,668,116+i*52,116,50,teal);piece(g,670,115+i*52,s.p.turn*types[i]);
            label(g,751,147+i*52,names[i],12,cream);
        }
    }else{
        label(g,726,96,"MATCH",19,gold);
        piece(g,700,110,s.p.turn*K);
        label(g,726,180,s.p.turn==1?"WHITE":"BLACK",19,cream);
        if(s.result){
            label(g,726,214,s.result==2?"DRAW":"CHECKMATE",15,coral);
            label(g,726,239,s.result==2?"GOOD GAME":s.result==1?"WHITE WINS":"BLACK WINS",14,gold);
            label(g,726,290,"NEW MATCH",13,teal);label(g,726,309,"ON THE LEFT",12,cream);
        }else{
            label(g,726,214,checked>=0?"CHECK!":s.cpu&&s.p.turn<0?"THINKING...":"YOUR MOVE",14,checked>=0?coral:teal);
            label(g,726,265,"TAP PIECE",13,cream);
            label(g,726,283,"THEN SQUARE",13,cream);
            label(g,726,320,"GOOD LUCK!",13,gold);
        }
    }
    g.rect(664,388,124,4,gold);
    label(g,726,417,"ONE MOVE",14,cream);label(g,726,437,"AT A TIME",14,cream);
}
}
void reset_ninja_chess(){start(true);}
void ninja_chess(raith::Game& g){
    Touch::Contact p[10];auto n=g.touch().get(p,10);
    if(!n)s.armed=true;
    if(n&&s.armed&&!s.held)touch_board(p[0].x,p[0].y);
    s.held=n!=0;
    ++s.tick;
    if(s.cpu&&s.p.turn<0&&!s.result){
        if(s.delay>0)--s.delay;
        else {auto m=computer(s.p);if(m.a>=0)play(m);}
    }
    draw(g);
}
