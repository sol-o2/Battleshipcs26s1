#ifndef BOARD_H
#define BOARD_H

#include "battleship.h"

typedef enum {
    BOARD_RESULT_OK = 0,
    BOARD_RESULT_INVALID_ARGUMENT,
    BOARD_RESULT_INVALID_SHIP_ID,
    BOARD_RESULT_INVALID_DIRECTION,
    BOARD_RESULT_OUT_OF_BOUNDS,
    BOARD_RESULT_OVERLAP,
    BOARD_RESULT_SHIP_ALREADY_PLACED,
    BOARD_RESULT_ALREADY_TARGETED,
    BOARD_RESULT_INVALID_BOARD_STATE
} BoardResult;

void board_initialize(Board *board);
bool board_is_coordinate_valid(int row, int column);
uint8_t board_get_ship_length(uint8_t ship_id);
const char *board_get_ship_name(uint8_t ship_id);
BoardResult board_can_place_ship(
    const Board *board,
    uint8_t ship_id,
    int start_row,
    int start_column,
    ShipDirection direction
);
BoardResult board_place_ship(
    Board *board,
    uint8_t ship_id,
    int start_row,
    int start_column,
    ShipDirection direction
);
BoardResult board_register_shot(
    Board *board,
    Ship ships[SHIP_COUNT],
    int row,
    int column,
    CellStatus *shot_status,
    Ship **sunk_ship
);
bool board_are_all_ships_sunk(const Ship ships[SHIP_COUNT]);
unsigned int board_count_remaining_ships(const Ship ships[SHIP_COUNT]);

#endif
