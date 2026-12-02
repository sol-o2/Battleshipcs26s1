#ifndef GAME_H
#define GAME_H

#include "battleship.h"

typedef enum {
    GAME_ACTION_OK = 0,
    GAME_ACTION_INVALID_ARGUMENT,
    GAME_ACTION_INVALID_PHASE,
    GAME_ACTION_INVALID_DIFFICULTY,
    GAME_ACTION_INVALID_SHIP_ID,
    GAME_ACTION_INVALID_DIRECTION,
    GAME_ACTION_OUT_OF_BOUNDS,
    GAME_ACTION_OVERLAP,
    GAME_ACTION_SHIP_ALREADY_PLACED,
    GAME_ACTION_ALREADY_TARGETED,
    GAME_ACTION_INTERNAL_ERROR
} GameActionResult;

void game_initialize(GameState *game);
GameActionResult game_start(
    GameState *game,
    Difficulty difficulty,
    unsigned int requested_seed
);
GameActionResult game_place_player_ship(
    GameState *game,
    uint8_t ship_id,
    int start_row,
    int start_column,
    ShipDirection direction
);
GameActionResult game_fire_player(GameState *game, int row, int column);

#endif
