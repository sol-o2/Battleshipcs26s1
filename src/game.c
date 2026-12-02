#include "game.h"

#include "board.h"

#include <string.h>

void game_initialize(GameState *game)
{
    if (game == NULL) {
        return;
    }

    memset(game, 0, sizeof(*game));
    board_initialize(&game->player_board);
    board_initialize(&game->computer_board);
    for (size_t index = 0; index < SHIP_COUNT; ++index) {
        const uint8_t ship_id = (uint8_t)(index + 1);
        const uint8_t ship_length = board_get_ship_length(ship_id);

        game->player_ships[index].id = ship_id;
        game->player_ships[index].length = ship_length;
        game->computer_ships[index].id = ship_id;
        game->computer_ships[index].length = ship_length;
    }
    game->difficulty = DIFFICULTY_TRAINING_SIM;
    game->phase = GAME_PHASE_DEPLOYMENT;
    game->result = GAME_RESULT_NONE;
    game->current_turn = GAME_TURN_PLAYER;
}
