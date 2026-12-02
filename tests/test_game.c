#include "ai.h"
#include "board.h"
#include "game.h"
#include "http.h"
#include "render.h"
#include "util.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static void test_can_place_validates_without_modifying_board(void)
{
    Board board;
    Board before;
    board_initialize(&board);
    assert(board_place_ship(
               &board, SHIP_DESTROYER, 0, 0, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);
    before = board;

    assert(board_can_place_ship(
               &board, SHIP_BATTLESHIP, 2, 2, SHIP_DIRECTION_SOUTH
           ) == BOARD_RESULT_OK);
    assert_boards_equal(&board, &before);

    assert(board_can_place_ship(
               &board, SHIP_BATTLESHIP, 8, 8, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OUT_OF_BOUNDS);
    assert_boards_equal(&board, &before);
}

static void test_ships_may_touch_without_overlapping(void)
{
    Board board;
    board_initialize(&board);

    assert(board_place_ship(
               &board, SHIP_DESTROYER, 0, 0, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);
    assert(board_place_ship(
               &board, SHIP_SUBMARINE, 1, 0, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);
    assert(board.cells[0][0].ship_id == SHIP_DESTROYER);
    assert(board.cells[0][1].ship_id == SHIP_DESTROYER);
    assert(board.cells[1][0].ship_id == SHIP_SUBMARINE);
    assert(board.cells[1][1].ship_id == SHIP_SUBMARINE);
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

static void initialize_test_fleet(Ship ships[SHIP_COUNT])
{
    for (size_t index = 0; index < SHIP_COUNT; ++index) {
        ships[index].id = (uint8_t)(index + 1);
        ships[index].length = board_get_ship_length(ships[index].id);
        ships[index].sections_hit = 0;
        ships[index].sunk = false;
    }
}

static void deploy_test_player_fleet(GameState *game)
{
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        assert(game_place_player_ship(
                   game,
                   ship_id,
                   ship_id - 1,
                   0,
                   SHIP_DIRECTION_EAST
               ) == GAME_ACTION_OK);
    }
    assert(game->phase == GAME_PHASE_COMBAT);
}

static void test_board_shots_hits_misses_and_sinking(void)
{
    Board board;
    Ship ships[SHIP_COUNT];
    CellStatus shot_status = CELL_UNTOUCHED;
    Ship *sunk_ship = NULL;
    board_initialize(&board);
    initialize_test_fleet(ships);
    assert(board_place_ship(
               &board, SHIP_DESTROYER, 5, 3, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);

    assert(board_register_shot(
               &board, ships, 5, 3, &shot_status, &sunk_ship
           ) == BOARD_RESULT_OK);
    assert(shot_status == CELL_HIT);
    assert(ships[SHIP_DESTROYER - 1].sections_hit == 1);
    assert(!ships[SHIP_DESTROYER - 1].sunk);
    assert(sunk_ship == NULL);

    assert(board_register_shot(
               &board, ships, 5, 4, &shot_status, &sunk_ship
           ) == BOARD_RESULT_OK);
    assert(shot_status == CELL_HIT);
    assert(ships[SHIP_DESTROYER - 1].sections_hit == 2);
    assert(ships[SHIP_DESTROYER - 1].sunk);
    assert(sunk_ship == &ships[SHIP_DESTROYER - 1]);
    assert(board_count_remaining_ships(ships) == SHIP_COUNT - 1);

    assert(board_register_shot(
               &board, ships, 0, 0, &shot_status, &sunk_ship
           ) == BOARD_RESULT_OK);
    assert(shot_status == CELL_MISS);
    assert(board.cells[0][0].status == CELL_MISS);
    assert(board_register_shot(
               &board, ships, 0, 0, &shot_status, &sunk_ship
           ) == BOARD_RESULT_ALREADY_TARGETED);
    assert(board_register_shot(
               &board, ships, BOARD_ROWS, 0, &shot_status, &sunk_ship
           ) == BOARD_RESULT_OUT_OF_BOUNDS);
}

static void test_game_seed_and_computer_fleet_are_reproducible(void)
{
    GameState first;
    GameState second;
    Board initial_computer_board;
    game_initialize(&first);
    assert(game_start(
               &first, DIFFICULTY_PREDATOR, 147258
           ) == GAME_ACTION_OK);
    initial_computer_board = first.computer_board;
    deploy_test_player_fleet(&first);
    assert(game_fire_player(&first, 0, 0) == GAME_ACTION_OK);

    game_initialize(&second);
    assert(game_start(
               &second, DIFFICULTY_PREDATOR, 147258
           ) == GAME_ACTION_OK);
    assert(first.actual_seed == 147258);
    assert(first.phase == GAME_PHASE_COMBAT);
    assert_boards_equal(&initial_computer_board, &second.computer_board);
    deploy_test_player_fleet(&second);
    assert(game_fire_player(&second, 0, 0) == GAME_ACTION_OK);
    assert_boards_equal(&first.computer_board, &second.computer_board);
    assert_boards_equal(&first.player_board, &second.player_board);

    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        unsigned int section_count = 0;
        for (int row = 0; row < BOARD_ROWS; ++row) {
            for (int column = 0; column < BOARD_COLUMNS; ++column) {
                const Cell *cell = &first.computer_board.cells[row][column];
                if (cell->ship_id == ship_id) {
                    ++section_count;
                }
            }
        }
        assert(section_count == board_get_ship_length(ship_id));
    }
}

static void test_game_shots_are_validated_and_turns_advance(void)
{
    GameState game;
    game_initialize(&game);
    assert(game_start(
               &game, DIFFICULTY_TRAINING_SIM, 6789
           ) == GAME_ACTION_OK);
    deploy_test_player_fleet(&game);

    int enemy_row = -1;
    int enemy_column = -1;
    int water_row = -1;
    int water_column = -1;
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (game.computer_board.cells[row][column].ship_id != 0 &&
                enemy_row == -1) {
                enemy_row = row;
                enemy_column = column;
            } else if (game.computer_board.cells[row][column].ship_id == 0 &&
                       water_row == -1) {
                water_row = row;
                water_column = column;
            }
        }
    }
    assert(enemy_row >= 0 && water_row >= 0);

    assert(game_fire_player(&game, enemy_row, enemy_column) == GAME_ACTION_OK);
    assert(game.computer_board.cells[enemy_row][enemy_column].status == CELL_HIT);
    assert(game.player_shots_fired == 1);
    assert(game.computer_shots_fired == 1);
    const unsigned int computer_shots = game.computer_shots_fired;

    StringBuffer combat_page;
    string_buffer_initialize(&combat_page);
    assert(render_combat_page(&game, NULL, &combat_page));
    assert(strstr(combat_page.data, "outgoing-hit") != NULL);
    assert(strstr(combat_page.data, "PLAYER HIT") != NULL);
    assert(strstr(combat_page.data, "PLAYER MISS") != NULL);
    assert(strstr(combat_page.data, "incoming-hit") != NULL ||
           strstr(combat_page.data, "incoming-miss") != NULL);
    string_buffer_destroy(&combat_page);

    assert(game_fire_player(&game, enemy_row, enemy_column) ==
           GAME_ACTION_ALREADY_TARGETED);
    assert(game.player_shots_fired == 1);
    assert(game.computer_shots_fired == computer_shots);

    assert(game_fire_player(&game, water_row, water_column) == GAME_ACTION_OK);
    assert(game.computer_board.cells[water_row][water_column].status == CELL_MISS);
    assert(game.player_shots_fired == 2);
    assert(game.computer_shots_fired == 2);
}

static void test_game_player_victory_stops_computer_turn(void)
{
    GameState game;
    game_initialize(&game);
    assert(game_start(
               &game, DIFFICULTY_TRAINING_SIM, 332211
           ) == GAME_ACTION_OK);
    game.phase = GAME_PHASE_COMBAT;
    board_initialize(&game.computer_board);
    initialize_test_fleet(game.computer_ships);
    for (size_t index = 0; index < SHIP_COUNT - 1; ++index) {
        game.computer_ships[index].sunk = true;
    }
    assert(board_place_ship(
               &game.computer_board, SHIP_DESTROYER, 0, 0, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);

    assert(game_fire_player(&game, 0, 0) == GAME_ACTION_OK);
    assert(game.phase == GAME_PHASE_COMBAT);
    const unsigned int computer_shots_before_win = game.computer_shots_fired;
    assert(game_fire_player(&game, 0, 1) == GAME_ACTION_OK);
    assert(game.phase == GAME_PHASE_FINISHED);
    assert(game.result == GAME_RESULT_PLAYER_WIN);
    assert(game.computer_shots_fired == computer_shots_before_win);
}

static void test_game_computer_defeat_detection(void)
{
    GameState game;
    game_initialize(&game);
    assert(game_start(
               &game, DIFFICULTY_TRAINING_SIM, 881122
           ) == GAME_ACTION_OK);
    board_initialize(&game.player_board);
    initialize_test_fleet(game.player_ships);
    for (size_t index = 0; index < SHIP_COUNT - 1; ++index) {
        game.player_ships[index].sunk = true;
    }
    game.player_ships[SHIP_DESTROYER - 1].length = 1;
    game.player_board.cells[BOARD_ROWS - 1][BOARD_COLUMNS - 1] = (Cell){
        SHIP_DESTROYER, 1, CELL_UNTOUCHED
    };
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (row != BOARD_ROWS - 1 || column != BOARD_COLUMNS - 1) {
                game.player_board.cells[row][column].status = CELL_MISS;
            }
        }
    }
    game.phase = GAME_PHASE_COMBAT;

    assert(game_fire_player(&game, 0, 0) == GAME_ACTION_OK);
    assert(game.phase == GAME_PHASE_FINISHED);
    assert(game.result == GAME_RESULT_COMPUTER_WIN);
    assert(game.computer_shots_fired == 1);
}

static void test_complete_game_reaches_a_terminal_result(void)
{
    GameState game;
    game_initialize(&game);
    assert(game_start(&game, DIFFICULTY_PILOT, 543210) == GAME_ACTION_OK);
    deploy_test_player_fleet(&game);

    for (unsigned int shot = 0;
         shot < BOARD_ROWS * BOARD_COLUMNS &&
         game.phase == GAME_PHASE_COMBAT;
         ++shot) {
        int target_row = -1;
        int target_column = -1;
        for (int row = 0; row < BOARD_ROWS && target_row < 0; ++row) {
            for (int column = 0; column < BOARD_COLUMNS; ++column) {
                if (game.computer_board.cells[row][column].status ==
                    CELL_UNTOUCHED) {
                    target_row = row;
                    target_column = column;
                    break;
                }
            }
        }
        assert(target_row >= 0);
        assert(game_fire_player(&game, target_row, target_column) ==
               GAME_ACTION_OK);
    }

    assert(game.phase == GAME_PHASE_FINISHED);
    assert(game.result == GAME_RESULT_PLAYER_WIN ||
           game.result == GAME_RESULT_COMPUTER_WIN);
}

static void test_titan_game_completes_using_observed_board(void)
{
    GameState game;
    game_initialize(&game);
    assert(game_start(&game, DIFFICULTY_TITAN_PROTOCOL, 7654321) ==
           GAME_ACTION_OK);
    deploy_test_player_fleet(&game);

    for (unsigned int shot = 0;
         shot < BOARD_ROWS * BOARD_COLUMNS &&
         game.phase == GAME_PHASE_COMBAT;
         ++shot) {
        int target_row = -1;
        int target_column = -1;
        for (int row = 0; row < BOARD_ROWS && target_row < 0; ++row) {
            for (int column = 0; column < BOARD_COLUMNS; ++column) {
                if (game.computer_board.cells[row][column].status ==
                    CELL_UNTOUCHED) {
                    target_row = row;
                    target_column = column;
                    break;
                }
            }
        }
        assert(target_row >= 0);
        assert(game_fire_player(&game, target_row, target_column) ==
               GAME_ACTION_OK);
    }

    assert(game.phase == GAME_PHASE_FINISHED);
    assert(game.result != GAME_RESULT_NONE);
}

static void test_ai_targets_only_unshot_observations(void)
{
    AiObservation observation = {0};
    int row = -1;
    int column = -1;
    for (Difficulty difficulty = DIFFICULTY_TRAINING_SIM;
         difficulty <= DIFFICULTY_TITAN_PROTOCOL;
         difficulty = (Difficulty)(difficulty + 1)) {
        util_seed_random(9876);
        assert(ai_choose_target(&observation, difficulty, &row, &column));
        assert(board_is_coordinate_valid(row, column));
        assert(observation.cells[row][column] == CELL_UNTOUCHED);
    }

    for (int current_row = 0; current_row < BOARD_ROWS; ++current_row) {
        for (int current_column = 0;
             current_column < BOARD_COLUMNS;
             ++current_column) {
            observation.cells[current_row][current_column] = CELL_MISS;
        }
    }
    observation.cells[0][1] = CELL_UNTOUCHED;
    observation.cells[1][1] = CELL_UNTOUCHED;
    util_seed_random(7);
    assert(ai_choose_target(
               &observation, DIFFICULTY_CERTIFIED_GRUNT, &row, &column
           ));
    assert(row == 1 && column == 1);

    observation.cells[4][4] = CELL_HIT;
    observation.cells[4][3] = CELL_UNTOUCHED;
    observation.cells[4][5] = CELL_UNTOUCHED;
    util_seed_random(8);
    assert(ai_choose_target(&observation, DIFFICULTY_PILOT, &row, &column));
    assert(row == 4 && (column == 3 || column == 5));
}

static void test_titan_heatmap_respects_known_hits_and_misses(void)
{
    AiObservation observation = {0};
    for (size_t index = 0; index < SHIP_COUNT - 1; ++index) {
        observation.known_sunk_ships[index] = true;
    }
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            observation.cells[row][column] = CELL_MISS;
        }
    }
    observation.cells[4][4] = CELL_HIT;
    observation.cells[4][5] = CELL_UNTOUCHED;

    int row = -1;
    int column = -1;
    util_seed_random(9182);
    assert(ai_choose_target(
               &observation, DIFFICULTY_TITAN_PROTOCOL, &row, &column
           ));
    assert(row == 4 && column == 5);
}

static void test_http_parser_handles_partial_requests_and_forms(void)
{
    const char request_text[] =
        "POST /start HTTP/1.1\r\n"
        "Host: 127.0.0.1\r\n"
        "Content-Type: application/x-www-form-urlencoded\r\n"
        "X-Requested-With: Battleship-Async\r\n"
        "Content-Length: 21\r\n\r\n"
        "seed=123&difficulty=5";
    HttpRequest request;
    size_t required_length;
    const size_t request_length = sizeof(request_text) - 1;
    assert(http_parse_request(
               request_text,
               request_length - 1,
               &request,
               &required_length
           ) == HTTP_PARSE_INCOMPLETE);
    assert(http_parse_request(
               request_text,
               request_length,
               &request,
               &required_length
           ) == HTTP_PARSE_COMPLETE);
    assert(strcmp(request.method, "POST") == 0);
    assert(strcmp(request.path, "/start") == 0);
    assert(request.is_async);

    char field[32];
    assert(http_get_form_value(&request, "seed", field, sizeof(field)));
    assert(strcmp(field, "123") == 0);
    assert(http_get_form_value(&request, "difficulty", field, sizeof(field)));
    assert(strcmp(field, "5") == 0);

    const char encoded_request[] =
        "POST /x HTTP/1.1\r\nContent-Length: 12\r\n\r\n"
        "name=Fleet+1";
    assert(http_parse_request(
               encoded_request,
               sizeof(encoded_request) - 1,
               &request,
               &required_length
           ) == HTTP_PARSE_COMPLETE);
    assert(!request.is_async);
    assert(http_get_form_value(&request, "name", field, sizeof(field)));
    assert(strcmp(field, "Fleet 1") == 0);
}

static void test_http_rejects_malformed_and_oversized_requests(void)
{
    const char bad_length[] =
        "POST /start HTTP/1.1\r\nContent-Length: 4097\r\n\r\n";
    HttpRequest request;
    size_t required_length;
    assert(http_parse_request(
               bad_length,
               sizeof(bad_length) - 1,
               &request,
               &required_length
           ) == HTTP_PARSE_TOO_LARGE);

    const char invalid_percent[] =
        "POST /x HTTP/1.1\r\nContent-Length: 7\r\n\r\nname=%GG";
    assert(http_parse_request(
               invalid_percent,
               sizeof(invalid_percent) - 1,
               &request,
               &required_length
           ) == HTTP_PARSE_COMPLETE);
    char field[32];
    assert(!http_get_form_value(&request, "name", field, sizeof(field)));

    const char duplicate_async_header[] =
        "GET / HTTP/1.1\r\n"
        "X-Requested-With: Battleship-Async\r\n"
        "x-requested-with: Battleship-Async\r\n"
        "Content-Length: 0\r\n\r\n";
    assert(http_parse_request(
               duplicate_async_header,
               sizeof(duplicate_async_header) - 1,
               &request,
               &required_length
           ) == HTTP_PARSE_BAD_REQUEST);
}

static void test_enemy_untouched_positions_are_not_rendered(void)
{
    GameState first;
    GameState second;
    game_initialize(&first);
    game_initialize(&second);
    first.phase = GAME_PHASE_COMBAT;
    second.phase = GAME_PHASE_COMBAT;
    first.started_at = 0;
    second.started_at = 0;
    initialize_test_fleet(first.player_ships);
    initialize_test_fleet(second.player_ships);
    initialize_test_fleet(first.computer_ships);
    initialize_test_fleet(second.computer_ships);
    assert(board_place_ship(
               &first.computer_board, SHIP_AIRCRAFT_CARRIER,
               0, 0, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);
    assert(board_place_ship(
               &second.computer_board, SHIP_AIRCRAFT_CARRIER,
               9, 0, SHIP_DIRECTION_EAST
           ) == BOARD_RESULT_OK);
    assert_boards_equal(&first.player_board, &second.player_board);

    StringBuffer first_page;
    StringBuffer second_page;
    string_buffer_initialize(&first_page);
    string_buffer_initialize(&second_page);
    assert(render_combat_page(&first, NULL, &first_page));
    assert(render_combat_page(&second, NULL, &second_page));
    assert(first_page.length == second_page.length);
    assert(memcmp(first_page.data, second_page.data, first_page.length) == 0);
    assert(strstr(first_page.data, "class=\"topbar\"") == NULL);
    assert(strstr(first_page.data, "FRONTIER COMBAT OPERATIONS") != NULL);
    string_buffer_destroy(&first_page);
    string_buffer_destroy(&second_page);
}

static void test_render_escapes_dynamic_notices(void)
{
    GameState game;
    StringBuffer page;
    game_initialize(&game);
    string_buffer_initialize(&page);
    assert(render_deployment_page(
        &game,
        "<script>alert('x')</script>",
        &page
    ));
    assert(strstr(page.data, "&lt;script&gt;") != NULL);
    assert(strstr(page.data, "<script>") == NULL);
    assert(strstr(page.data, "class=\"topbar\"") == NULL);
    assert(strstr(page.data, "FRONTIER OPS / PILOT LINK") != NULL);
    assert(strstr(page.data, "FRONTIER DEFENSE GRID // PILOT SIMULATION") != NULL);
    assert(strstr(page.data, "src=\"/app.js\"") != NULL);
    assert(strstr(page.data, "HOLD THE <em>LINE</em>") != NULL);
    assert(strstr(page.data, "data-difficulty-step=\"5\"") != NULL);
    assert(strstr(page.data, "data-difficulty-name>Training Sim") != NULL);
    string_buffer_destroy(&page);
}

static void set_post_form(
    HttpRequest *request,
    const char *path,
    const char *body
)
{
    memset(request, 0, sizeof(*request));
    (void)snprintf(request->method, sizeof(request->method), "POST");
    (void)snprintf(request->path, sizeof(request->path), "%s", path);
    request->body_length = strlen(body);
    assert(request->body_length <= sizeof(request->body) - 1);
    memcpy(request->body, body, request->body_length + 1);
}

static void set_async_post_form(
    HttpRequest *request,
    const char *path,
    const char *body
)
{
    set_post_form(request, path, body);
    request->is_async = true;
}

static void reset_response(StringBuffer *response)
{
    string_buffer_destroy(response);
    string_buffer_initialize(response);
}

static void test_async_posts_update_pages_without_redirects(void)
{
    GameState game;
    HttpRequest request = {0};
    StringBuffer response;
    game_initialize(&game);
    string_buffer_initialize(&response);

    set_async_post_form(&request, "/start", "seed=24680&difficulty=3");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 200 OK") != NULL);
    assert(strstr(response.data, "Location:") == NULL);
    assert(strstr(response.data, "placement-layout") != NULL);
    assert(strstr(response.data, "data-page-path=\"/place\"") != NULL);

    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        char form[96];
        (void)snprintf(
            form,
            sizeof(form),
            "ship_id=%u&row=%u&column=0&direction=3",
            (unsigned int)ship_id,
            (unsigned int)(ship_id - 1)
        );
        reset_response(&response);
        set_async_post_form(&request, "/place", form);
        assert(http_handle_request(&game, &request, &response));
        assert(strstr(response.data, "HTTP/1.1 200 OK") != NULL);
        assert(strstr(response.data, "Location:") == NULL);
    }
    assert(game.phase == GAME_PHASE_COMBAT);
    assert(strstr(response.data, "FRONTIER COMBAT OPERATIONS") != NULL);
    assert(strstr(response.data, "data-timer-active=\"true\"") != NULL);
    assert(strstr(response.data, "data-page-path=\"/game\"") != NULL);
    assert(strstr(response.data, "http-equiv=\"refresh\"") == NULL);

    reset_response(&response);
    set_async_post_form(&request, "/fire", "row=0&column=0");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 200 OK") != NULL);
    assert(strstr(response.data, "Location:") == NULL);
    assert(game.player_shots_fired == 1);
    assert(game.computer_shots_fired == 1);

    reset_response(&response);
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 400 Bad Request") != NULL);
    assert(strstr(response.data, "already been targeted") != NULL);
    assert(strstr(response.data, "Location:") == NULL);
    assert(game.player_shots_fired == 1);
    assert(game.computer_shots_fired == 1);

    reset_response(&response);
    set_async_post_form(&request, "/restart", "");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 200 OK") != NULL);
    assert(strstr(response.data, "Location:") == NULL);
    assert(strstr(response.data, "FRONTIER OPS / PILOT LINK") != NULL);
    assert(strstr(response.data, "data-page-path=\"/\"") != NULL);
    assert(game.phase == GAME_PHASE_DEPLOYMENT);

    string_buffer_destroy(&response);
}

static void test_http_routes_validate_actions_and_use_prg(void)
{
    GameState game;
    HttpRequest request = {0};
    StringBuffer response;
    game_initialize(&game);
    string_buffer_initialize(&response);

    (void)snprintf(request.method, sizeof(request.method), "GET");
    (void)snprintf(request.path, sizeof(request.path), "/");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 200 OK") != NULL);
    assert(strstr(response.data, "action=\"/start\"") != NULL);
    assert(strstr(response.data, "href=\"/style.css\"") != NULL);
    assert(strstr(response.data, "src=\"/app.js\"") != NULL);
    assert(strstr(response.data, "id=\"difficulty-select\"") != NULL);
    reset_response(&response);

    (void)snprintf(request.method, sizeof(request.method), "GET");
    (void)snprintf(request.path, sizeof(request.path), "/style.css");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 200 OK") != NULL);
    assert(strstr(response.data, "text/css") != NULL);
    assert(strstr(response.data, ".shot-hit") != NULL);
    assert(strstr(response.data, ".page-shell{margin:12px auto}") != NULL);
    assert(strstr(response.data, ".topbar") == NULL);
    assert(strstr(response.data, ".panel:after{") != NULL);
    assert(strstr(response.data, ".hud strong{font-size:15px}") != NULL);
    assert(strstr(response.data, ".shot-legend{") != NULL);
    assert(strstr(response.data, ".difficulty-scale span.active") != NULL);
    reset_response(&response);

    set_post_form(&request, "/start", "seed=24680&difficulty=3");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 303 See Other") != NULL);
    assert(strstr(response.data, "Location: /place") != NULL);
    assert(game.phase == GAME_PHASE_PLACEMENT);
    reset_response(&response);

    (void)snprintf(request.method, sizeof(request.method), "GET");
    (void)snprintf(request.path, sizeof(request.path), "/place");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "src=\"/app.js\"") != NULL);
    assert(strstr(response.data, "data-ship-card") != NULL);
    assert(strstr(response.data, "data-placement-board") != NULL);
    assert(strstr(response.data, "placement-layout") != NULL);
    assert(strstr(response.data, "Heading controls") != NULL);
    reset_response(&response);

    (void)snprintf(request.method, sizeof(request.method), "GET");
    (void)snprintf(request.path, sizeof(request.path), "/app.js");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 200 OK") != NULL);
    assert(strstr(response.data, "text/javascript") != NULL);
    assert(strstr(response.data, "dragstart") != NULL);
    assert(strstr(response.data, "arrowup") != NULL);
    assert(strstr(response.data, "arrowleft") != NULL);
    assert(strstr(response.data, "arrowright") != NULL);
    assert(strstr(response.data, "requestSubmit") != NULL);
    assert(strstr(response.data, "difficultyNames") != NULL);
    assert(strstr(response.data, "data-difficulty-step") != NULL);
    assert(strstr(response.data, "--range-progress") != NULL);
    assert(strstr(response.data, "fetch(form.action") != NULL);
    assert(strstr(response.data, "Battleship-Async") != NULL);
    assert(strstr(response.data, "DOMParser") != NULL);
    assert(strstr(response.data, "history.replaceState") != NULL);
    assert(strstr(response.data, "gameStartedAt") != NULL);
    reset_response(&response);

    set_post_form(&request, "/place", "ship_id=1&row=9&column=8&direction=3");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 400 Bad Request") != NULL);
    assert(game.player_board.cells[9][8].ship_id == 0);
    assert(game.player_shots_fired == 0);
    reset_response(&response);

    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        char form[96];
        (void)snprintf(
            form,
            sizeof(form),
            "ship_id=%u&row=%u&column=0&direction=3",
            (unsigned int)ship_id,
            (unsigned int)(ship_id - 1)
        );
        set_post_form(&request, "/place", form);
        assert(http_handle_request(&game, &request, &response));
        assert(strstr(response.data, "HTTP/1.1 303 See Other") != NULL);
        reset_response(&response);
    }
    assert(game.phase == GAME_PHASE_COMBAT);

    (void)snprintf(request.method, sizeof(request.method), "GET");
    (void)snprintf(request.path, sizeof(request.path), "/game");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 200 OK") != NULL);
    assert(strstr(response.data, "action=\"/fire\"") != NULL);
    assert(strstr(response.data, "src=\"/app.js\"") != NULL);
    assert(strstr(response.data, "data-game-started-at=") != NULL);
    assert(strstr(response.data, "http-equiv=\"refresh\"") == NULL);
    reset_response(&response);

    set_post_form(&request, "/fire", "row=0&column=0");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 303 See Other") != NULL);
    assert(game.player_shots_fired == 1);
    assert(game.computer_shots_fired == 1);
    reset_response(&response);

    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 400 Bad Request") != NULL);
    assert(game.player_shots_fired == 1);
    assert(game.computer_shots_fired == 1);
    reset_response(&response);

    set_post_form(&request, "/restart", "");
    assert(http_handle_request(&game, &request, &response));
    assert(strstr(response.data, "HTTP/1.1 303 See Other") != NULL);
    assert(strstr(response.data, "Location: /") != NULL);
    assert(game.phase == GAME_PHASE_DEPLOYMENT);
    string_buffer_destroy(&response);
}

int main(void)
{
    test_board_initialization();
    test_coordinate_validation();
    test_ship_lengths();
    test_valid_placement_in_every_direction();
    test_placement_at_board_edges();
    test_can_place_validates_without_modifying_board();
    test_ships_may_touch_without_overlapping();
    test_invalid_and_overlapping_placements_are_atomic();
    test_game_initialization_owns_both_boards();
    test_board_shots_hits_misses_and_sinking();
    test_game_seed_and_computer_fleet_are_reproducible();
    test_game_shots_are_validated_and_turns_advance();
    test_game_player_victory_stops_computer_turn();
    test_game_computer_defeat_detection();
    test_complete_game_reaches_a_terminal_result();
    test_titan_game_completes_using_observed_board();
    test_ai_targets_only_unshot_observations();
    test_titan_heatmap_respects_known_hits_and_misses();
    test_http_parser_handles_partial_requests_and_forms();
    test_http_rejects_malformed_and_oversized_requests();
    test_enemy_untouched_positions_are_not_rendered();
    test_render_escapes_dynamic_notices();
    test_async_posts_update_pages_without_redirects();
    test_http_routes_validate_actions_and_use_prg();

    puts("All Battleship core, AI, HTTP, and rendering tests passed.");
    return 0;
}
