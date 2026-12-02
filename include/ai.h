#ifndef AI_H
#define AI_H

#include "battleship.h"

typedef struct {
    CellStatus cells[BOARD_ROWS][BOARD_COLUMNS];
    bool known_sunk_ships[SHIP_COUNT];
    bool known_sunk_cells[BOARD_ROWS][BOARD_COLUMNS];
} AiObservation;

bool ai_choose_target(
    const AiObservation *observation,
    Difficulty difficulty,
    int *row,
    int *column
);

#endif
