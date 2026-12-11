#pragma once
#include <stdint.h>
namespace irie_pixel {
struct Target {
    void* user;
    void (*rect)(void*,int,int,int,int,uint32_t);
};
// Touch is expressed in 200x120 logical pixels; -1 means no contact.
void reset();
void frame(Target target,int x,int y);
}
