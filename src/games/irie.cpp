#include "games.h"
#include "irie_pixels.h"

void reset_irie(){irie_pixel::reset();}
void irie(raith::Game& game){
    Touch::Contact contacts[10];
    const auto n=game.touch().get(contacts,10);
    int x=-1,y=-1;
    if(n){x=contacts[0].x/4;y=contacts[0].y/4;}
    irie_pixel::frame({&game,[](void* user,int x,int y,int w,int h,uint32_t color){
        static_cast<raith::Game*>(user)->rect(x*4,y*4,w*4,h*4,color);
    }},x,y);
}
