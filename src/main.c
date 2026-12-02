#include "game.h"
#include "server.h"

int main(void)
{
    GameState game;
    game_initialize(&game);
    return server_run(&game);
}
