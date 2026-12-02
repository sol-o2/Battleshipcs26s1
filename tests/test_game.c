#include "board.h"
#include "game.h"

#include <assert.h>
#include <stdio.h>

static void assert_boards_equal(const Board *left, const Board *right)
{
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *left_cell = &left->cells[row][column];
            const Cell *right_cell = &right->cells[row][column];
            assert(left_cell->ship_id == right_cell->ship_id);
            assert(left_cell->section_index == right_cell->section_index);
            assert(left_cell->status == right_cell->status);
        }
    }
}

static void test_board_initialization(void)
{
    Board board;
    board_initialize(&board);

    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            assert(board.cells[row][column].ship_id == 0);
            assert(board.cells[row][column].section_index == 0);
            assert(board.cells[row][column].status == CELL_UNTOUCHED);
        }
    }
}

static void test_coordinate_validation(void)
{
    assert(board_is_coordinate_valid(0, 0));
    assert(board_is_coordinate_valid(BOARD_ROWS - 1, BOARD_COLUMNS - 1));
    assert(!board_is_coordinate_valid(-1, 0));
    assert(!board_is_coordinate_valid(0, BOARD_COLUMNS));
}

static void test_ship_lengths(void)
{
    assert(board_get_ship_length(SHIP_AIRCRAFT_CARRIER) == 5);
    assert(board_get_ship_length(SHIP_BATTLESHIP) == 4);
    assert(board_get_ship_length(SHIP_CRUISER) == 3);
    assert(board_get_ship_length(SHIP_SUBMARINE) == 3);
    assert(board_get_ship_length(SHIP_DESTROYER) == 2);
    assert(board_get_ship_length(0) == 0);
    assert(board_get_ship_length(6) == 0);
}

static void test_valid_placement_in_every_direction(void)
{
    static const struct {
        int row;
        int column;
        ShipDirection direction;
    } cases[] = {
        {4, 0, SHIP_DIRECTION_NORTH},
        {5, 1, SHIP_DIRECTION_SOUTH},
        {0, 4, SHIP_DIRECTION_WEST},
        {1, 5, SHIP_DIRECTION_EAST}
    };

    for (size_t test = 0; test < sizeof(cases) / sizeof(cases[0]); ++test) {
        Board board;
        board_initialize(&board);
        assert(board_place_ship(
                   &board,
                   SHIP_AIRCRAFT_CARRIER,
                   cases[test].row,
                   cases[test].column,
                   cases[test].direction
               ) == BOARD_RESULT_OK);

        for (uint8_t section = 0; section < 5; ++section) {
            int row = cases[test].row;
            int column = cases[test].column;
            switch (cases[test].direction) {
                case SHIP_DIRECTION_NORTH:
                    row -= section;
                    break;
                case SHIP_DIRECTION_SOUTH:
                    row += section;
                    break;
                case SHIP_DIRECTION_WEST:
                    column -= section;
                    break;
                case SHIP_DIRECTION_EAST:
                    column += section;
                    break;
            }
            assert(board.cells[row][column].ship_id == SHIP_AIRCRAFT_CARRIER);
            assert(board.cells[row][column].section_index == section + 1);
            assert(board.cells[row][column].status == CELL_UNTOUCHED);
        }
    }
}

static void test_placement_at_board_edges(void)
{
    Board board;
    board_initialize(&board);
    assert(board_place_ship(
               &board, SHIP_DESTROYER, 1, 0, SHIP_DIRECTION_NORTH
           ) == BOARD_RESULT_OK);

    board_initialize(&board);
    assert(board_place_ship(
               &board,
               SHIP_DESTROYER,
               BOARD_ROWS - 2,
               BOARD_COLUMNS - 1,
               SHIP_DIRECTION_SOUTH
           ) == BOARD_RESULT_OK);

    board_initialize(&board);
    assert(board_place_ship(
               &board, SHIP_DESTROYER, 0, 1, SHIP_DIRECTION_WEST
           ) == BOARD_RESULT_OK);

    board_initialize(&board);
    assert(board_place_ship(
               &board,
               SHIP_DESTROYER,
               BOARD_ROWS - 1,
               BOARD_COLUMNS - 2,
               SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);
}

static void test_invalid_and_overlapping_placements_are_atomic(void)
{
    Board board;
    Board before;
    board_initialize(&board);
    assert(board_place_ship(
               &board, SHIP_AIRCRAFT_CARRIER, 4, 4, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);

    before = board;
    assert(board_place_ship(
               &board, SHIP_BATTLESHIP, 4, 6, SHIP_DIRECTION_SOUTH
           ) == BOARD_RESULT_OVERLAP);
    assert_boards_equal(&board, &before);

    assert(board_place_ship(
               &board, SHIP_BATTLESHIP, 0, 0, SHIP_DIRECTION_NORTH
           ) == BOARD_RESULT_OUT_OF_BOUNDS);
    assert_boards_equal(&board, &before);

    assert(board_place_ship(
               &board, SHIP_BATTLESHIP, -1, 0, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OUT_OF_BOUNDS);
    assert_boards_equal(&board, &before);

    assert(board_place_ship(
               &board, SHIP_BATTLESHIP, 0, 0, (ShipDirection)4
           ) == BOARD_RESULT_INVALID_DIRECTION);
    assert_boards_equal(&board, &before);

    assert(board_place_ship(&board, 0, 0, 0, SHIP_DIRECTION_EAST) ==
           BOARD_RESULT_INVALID_SHIP_ID);
    assert_boards_equal(&board, &before);

    assert(board_place_ship(
               &board, SHIP_AIRCRAFT_CARRIER, 8, 8, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_SHIP_ALREADY_PLACED);
    assert_boards_equal(&board, &before);

    assert(board_place_ship(
               NULL, SHIP_DESTROYER, 0, 0, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_INVALID_ARGUMENT);
}

static void test_game_initialization_owns_both_boards(void)
{
    GameState game;
    game_initialize(&game);

    assert(game.phase == GAME_PHASE_DEPLOYMENT);
    assert(game.result == GAME_RESULT_NONE);
    assert(game.current_turn == GAME_TURN_PLAYER);
    assert(game.difficulty == DIFFICULTY_TRAINING_SIM);
    assert_boards_equal(&game.player_board, &game.computer_board);
    for (size_t index = 0; index < SHIP_COUNT; ++index) {
        assert(game.player_ships[index].id == index + 1);
        assert(game.player_ships[index].length ==
               board_get_ship_length((uint8_t)(index + 1)));
        assert(game.computer_ships[index].id == index + 1);
        assert(game.computer_ships[index].length ==
               board_get_ship_length((uint8_t)(index + 1)));
    }
}

int main(void)
{
    test_board_initialization();
    test_coordinate_validation();
    test_ship_lengths();
    test_valid_placement_in_every_direction();
    test_placement_at_board_edges();
    test_invalid_and_overlapping_placements_are_atomic();
    test_game_initialization_owns_both_boards();

    puts("All board and initialization tests passed.");
    return 0;
}
