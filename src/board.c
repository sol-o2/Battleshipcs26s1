#include "board.h"

#include <string.h>

static const uint8_t ship_lengths[SHIP_COUNT] = {5, 4, 3, 3, 2};

void board_initialize(Board *board)
{
    if (board != NULL) {
        memset(board, 0, sizeof(*board));
    }
}

bool board_is_coordinate_valid(int row, int column)
{
    return row >= 0 && row < BOARD_ROWS &&
           column >= 0 && column < BOARD_COLUMNS;
}

uint8_t board_get_ship_length(uint8_t ship_id)
{
    if (ship_id < SHIP_AIRCRAFT_CARRIER || ship_id > SHIP_DESTROYER) {
        return 0;
    }

    return ship_lengths[ship_id - SHIP_AIRCRAFT_CARRIER];
}

static bool is_valid_direction(ShipDirection direction)
{
    return direction >= SHIP_DIRECTION_NORTH &&
           direction <= SHIP_DIRECTION_EAST;
}

static void get_section_coordinate(
    int start_row,
    int start_column,
    ShipDirection direction,
    uint8_t section_offset,
    int *row,
    int *column
)
{
    *row = start_row;
    *column = start_column;

    switch (direction) {
        case SHIP_DIRECTION_NORTH:
            *row -= section_offset;
            break;
        case SHIP_DIRECTION_SOUTH:
            *row += section_offset;
            break;
        case SHIP_DIRECTION_WEST:
            *column -= section_offset;
            break;
        case SHIP_DIRECTION_EAST:
            *column += section_offset;
            break;
    }
}

BoardResult board_can_place_ship(
    const Board *board,
    uint8_t ship_id,
    int start_row,
    int start_column,
    ShipDirection direction
)
{
    if (board == NULL) {
        return BOARD_RESULT_INVALID_ARGUMENT;
    }

    const uint8_t ship_length = board_get_ship_length(ship_id);
    if (ship_length == 0) {
        return BOARD_RESULT_INVALID_SHIP_ID;
    }
    if (!is_valid_direction(direction)) {
        return BOARD_RESULT_INVALID_DIRECTION;
    }
    if (!board_is_coordinate_valid(start_row, start_column)) {
        return BOARD_RESULT_OUT_OF_BOUNDS;
    }

    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (board->cells[row][column].ship_id == ship_id) {
                return BOARD_RESULT_SHIP_ALREADY_PLACED;
            }
        }
    }

    for (uint8_t section = 0; section < ship_length; ++section) {
        int row;
        int column;
        get_section_coordinate(
            start_row, start_column, direction, section, &row, &column
        );

        if (!board_is_coordinate_valid(row, column)) {
            return BOARD_RESULT_OUT_OF_BOUNDS;
        }
        if (board->cells[row][column].ship_id != 0) {
            return BOARD_RESULT_OVERLAP;
        }
    }

    return BOARD_RESULT_OK;
}

BoardResult board_place_ship(
    Board *board,
    uint8_t ship_id,
    int start_row,
    int start_column,
    ShipDirection direction
)
{
    const BoardResult result = board_can_place_ship(
        board, ship_id, start_row, start_column, direction
    );
    if (result != BOARD_RESULT_OK) {
        return result;
    }

    const uint8_t ship_length = board_get_ship_length(ship_id);
    for (uint8_t section = 0; section < ship_length; ++section) {
        int row;
        int column;
        get_section_coordinate(
            start_row, start_column, direction, section, &row, &column
        );

        board->cells[row][column].ship_id = ship_id;
        board->cells[row][column].section_index = (uint8_t)(section + 1);
        board->cells[row][column].status = CELL_UNTOUCHED;
    }

    return BOARD_RESULT_OK;
}
