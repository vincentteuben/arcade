#include "games.h"

void hello_world(raith::Game& game)
{
    game.clear(raith::Black);
    game.text(100, 260, "Hello World!", 48, raith::White);
}
