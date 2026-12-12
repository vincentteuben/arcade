#include "launcher.h"
#include "games.h"

namespace {
using raith::Color;
constexpr Color green = 0x20D060FFu;
constexpr Color panel = 0x102B1CFFu;
constexpr Color background = 0x0B111CFFu;
constexpr Color surface = 0x172334FFu;
constexpr Color ink = 0xF4F7FFFFu;
constexpr Color muted = 0xA6B8CFFFu;
struct Rect {
    int x,y,w,h;
    bool contains(int px,int py) const {
        return px>=x && px<x+w && py>=y && py<y+h;
    }
};
constexpr Rect back{24,400,200,56};
struct Entry {
    const char* title;
    const char* second;
    const char* category;
    Color accent;
    void (*draw)(raith::Game&);
    void (*reset)();
};
constexpr Entry games[] = {
    {"HELLO", "WORLD", "SYSTEM", 0x73C8FFFFu, hello_world, nullptr},
    {"PONG", "", "CLASSIC", 0xE2F0FFFFu, pong, reset_pong},
    {"FROGGER", "", "CLASSIC", 0x7DE57AFFu, frogger, reset_frogger},
    {"PAC-MAN", "", "CLASSIC", 0xFFD34EFFu, pacman, reset_pacman},
    {"SPACE", "INVADERS", "CLASSIC", 0xB49BFFFFu, space_invaders, reset_space_invaders},
    {"PRISM", "", "PUZZLE", 0x66EEE9FFu, prism, reset_prism},
    {"BLOCKWORLD", "", "SANDBOX", 0x9FE378FFu, blockworld, reset_blockworld},
    {"IRIE", "", "PIXEL SURF", 0xFFD05AFFu, irie, reset_irie},
    {"NINJA", "CHESS", "TIMO EDITION", 0xFF9B64FFu, ninja_chess, reset_ninja_chess},
    {"KNOTS", "", "MARIELLE", 0xF5C78AFFu, knots, reset_knots},
    {"DOEKIE", "TEST PARK", "TIMO EDITION", 0xFFD04CFFu, doekie_test_park, reset_doekie}
};
constexpr int game_count = sizeof(games)/sizeof(games[0]);
static_assert(game_count == 11, "Update the arcade grid and artwork when adding games");
Rect tile(int index) {
    return {24+(index%6)*126,116+(index/6)*164,122,152};
}

// Small fixed 5x7 font: no vector rasterizer, allocation or antialiasing.
constexpr unsigned char letters[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14}, {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
    {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}
};
constexpr unsigned char digits[][7] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}
};
int label_width(const char* s, int scale) {
    int n=0;
    while(*s++) ++n;
    return n ? (n*6-1)*scale : 0;
}
void label(raith::Game& g, int x, int y, const char* s, int scale, Color c) {
    for(;*s;++s,x+=6*scale) {
        for(int row=0;row<7;++row) {
            unsigned bits=0;
            if(*s>='A'&&*s<='Z') bits=letters[*s-'A'][row];
            else if(*s>='0'&&*s<='9') bits=digits[*s-'0'][row];
            else if(*s=='-'&&row==3) bits=14;
            for(int col=0;col<5;) {
                if(!(bits&(16u>>col))) { ++col; continue; }
                int start=col++;
                while(col<5&&(bits&(16u>>col))) ++col;
                g.rect(x+start*scale,y+row*scale,(col-start)*scale,scale,c);
            }
        }
    }
}
void centered_label(raith::Game& g, Rect r, int y, const char* s, int scale, Color c) {
    if(!*s) return;
    while(scale>1 && label_width(s,scale)>r.w-12) --scale;
    label(g,r.x+(r.w-label_width(s,scale))/2,y,s,scale,c);
}

// Original static pixel-art covers. A = game accent, B = light, C = contrast.
constexpr const char* art[][8] = {
    {"AAAAAAAAAAAA","A..........A","A.B........A","A..B.......A","A.B...BBBB.A","A..........A","AAAAAAAAAAAA","...AAAAAA..."},
    {"A....B......","A....B......","A....B....AA",".....B....AA","..BB.B....AA","AA...B......","AA...B......",".....B......"},
    {"..AA....AA..",".ABBA..ABBA.",".AAAAAAAAAA.","..AACCCCAA..","...AAAAAA...","..AA.AA.AA..",".AA..AA..AA.","AA........AA"},
    {"...AAAAAA...","..AAAAAAAA..",".AAAABAAAA..",".AAAAAAA....",".AAAAA......",".AAAAAAA....","..AAAAAAAA..","...AAAAAA..."},
    {"..A......A..","...A....A...","..AAAAAAAA..",".AABAAAABAA.","AAAAAAAAAAAA","A.AAAAAAAA.A","A.A......A.A","...AA..AA..."},
    {".....B......","....BAB.....","...BAAAB....","..BAAAAAB...","..CCCCCCC...","...CAAAC....","....CAC.....",".....C......"},
    {"....AAAA....","..AAAAAAAA..","AAAAAAAAAAAA","BBAAAAAACCCC","BBBBBBCCCCCC","BBBBBBCCCCCC","BBBBBBCCCCCC","..BBBBCCCC.."},
    {"........AA..",".......AAAA.","..B....AAAA.","..BB....AA..",".BBBB.......","CCCCBBBBB...","CCCCCCCCCCCC","..CCCCCCCC.."},
    {"...AAAAAA...","..AAAAAAAA..","..ABBBBBAA..","..ACCCCAAA..","...AAAAAA...","....AAAA....","...AAAAAA...","..AAAAAAAA.."},
    {"..AAAA......",".AA..AA.....","AA....AA....","AA....AA....",".AA..AABBBB.","..AAAAB...BB","......B...BB",".......BBBB."},
    {"..BB....BB..","..BB....BB..","...BBBBBB...","..BBCBBCBB..","...BBBBBB...","..AAAAAA....","..AAAAAAA...","...C...C...."}
};
static_assert(sizeof(art)/sizeof(art[0]) == game_count, "One cover per game");
void cover(raith::Game& g, Rect r, int index) {
    const Color colors[]={games[index].accent,ink,0x537292FFu};
    constexpr int scale=6;
    const int x=r.x+(r.w-12*scale)/2, y=r.y+23;
    for(int row=0;row<8;++row) {
        const char* line=art[index][row];
        for(int col=0;col<12;) {
            const char p=line[col];
            const int start=col++;
            while(col<12 && line[col]==p) ++col;
            if(p>='A' && p<='C')
                g.rect(x+start*scale,y+row*scale,(col-start)*scale,scale,colors[p-'A']);
        }
    }
}
void button(raith::Game& g, Rect r, const char* text, float size) {
    g.rect(r.x,r.y,r.w,r.h,green);
    g.rect(r.x+2,r.y+2,r.w-4,r.h-4,panel);
    while(size>12 && g.text_width(text,size)>r.w-24) size-=1;
    g.text(r.x+(r.w-g.text_width(text,size))/2,
           r.y+r.h/2+size/3,text,size,green);
}
void menu(raith::Game& g) {
    g.clear(background);
    g.rect(24,18,8,28,0xFF5252FFu);
    g.rect(34,18,8,28,0xFFD800FFu);
    g.rect(44,18,8,28,green);
    label(g,64,18,"RAITH ARCADE",4,ink);
    label(g,24,62,"SELECT A GAME",2,muted);
    label(g,630,62,"11 GAMES",2,muted);
    g.rect(24,94,752,2,0x34445AFFu);
    for(int i=0;i<game_count;++i) {
        const Rect r=tile(i);
        const Entry& e=games[i];
        g.rect(r.x,r.y,r.w,r.h,0x34445AFFu);
        g.rect(r.x+1,r.y+1,r.w-2,r.h-2,surface);
        g.rect(r.x+1,r.y+1,r.w-2,4,e.accent);
        g.rect(r.x+8,r.y+12,r.w-16,70,background);
        cover(g,r,i);
        centered_label(g,r,r.y+91,e.title,2,ink);
        centered_label(g,r,r.y+108,e.second,2,ink);
        g.rect(r.x+12,r.y+125,r.w-24,1,0x34445AFFu);
        centered_label(g,r,r.y+135,e.category,1,e.accent);
    }
    label(g,24,452,"TOUCH ANY GAME TO PLAY",2,muted);
    label(g,630,452,"POCKETOS",2,muted);
}
}

void arcade::Launcher::frame(raith::Game& g) {
    Touch::Contact contacts[10];
    const auto n = g.touch().get(contacts,10);
    if(n && !held_) {
        const auto& p = contacts[0];
        if(selected_>=0) {
            if(back.contains(p.x,p.y)) selected_=-1;
        } else {
            for(int i=0;i<game_count;++i)
                if(tile(i).contains(p.x,p.y)) { selected_=i; if(games[i].reset) games[i].reset(); break; }
        }
    }
    held_ = n!=0;
    if(selected_>=0) {
        menu_dirty_=true;
        games[selected_].draw(g);
        if(games[selected_].draw!=irie) button(g,back,"BACK",24); // IRIE draws its own bitmap Back
    } else if(menu_dirty_) {
        // The pinned RAITH hosts retain the application framebuffer.
        // Leave it untouched until a game has replaced the menu.
        menu(g);
        menu_dirty_=false;
    }
}

void frame(raith::Game& game) {
    static arcade::Launcher launcher;
    launcher.frame(game);
}
