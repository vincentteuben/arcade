#pragma once
#include "raith_game.h"

namespace arcade {
class Launcher {
public:
    void frame(raith::Game& game);
    bool in_game() const { return selected_ >= 0; }
private:
    int selected_ = -1;
    bool held_ = false;
    bool menu_dirty_ = true;
};
}
