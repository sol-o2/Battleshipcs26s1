#include "game.h"

#include "ai.h"
#include "board.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define COMPUTER_RANDOM_ATTEMPTS 256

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

static void initialize_ships(Ship ships[SHIP_COUNT])
{
    for (size_t index = 0; index < SHIP_COUNT; ++index) {
        ships[index].id = (uint8_t)(index + 1);
        ships[index].length = board_get_ship_length(ships[index].id);
        ships[index].sections_hit = 0;
        ships[index].sunk = false;
    }
}

static bool place_computer_fleet(GameState *game)
{
    for (size_t index = 0; index < SHIP_COUNT; ++index) {
        const uint8_t ship_id = (uint8_t)(index + 1);
        bool placed = false;
        for (int attempt = 0; attempt < COMPUTER_RANDOM_ATTEMPTS; ++attempt) {
            unsigned int random_row;
            unsigned int random_column;
            unsigned int random_direction;
            (void)util_random_bounded(BOARD_ROWS, &random_row);
            (void)util_random_bounded(BOARD_COLUMNS, &random_column);
            (void)util_random_bounded(4, &random_direction);
            const int row = (int)random_row;
            const int column = (int)random_column;
            const ShipDirection direction = (ShipDirection)random_direction;
            if (board_place_ship(
                    &game->computer_board,
                    ship_id,
                    row,
                    column,
                    direction
                ) == BOARD_RESULT_OK) {
                placed = true;
                break;
            }
        }

        if (!placed) {
            board_initialize(&game->computer_board);
            for (uint8_t fallback_ship = 1;
                 fallback_ship <= SHIP_COUNT;
                 ++fallback_ship) {
                if (board_place_ship(
                        &game->computer_board,
                        fallback_ship,
                        fallback_ship - 1,
                        0,
                        SHIP_DIRECTION_EAST
                    ) != BOARD_RESULT_OK) {
                    return false;
                }
            }
            return true;
        }
    }
    return true;
}

static bool board_has_complete_fleet(const Board *board)
{
    unsigned int section_counts[SHIP_COUNT + 1] = {0};
    bool sections_seen[SHIP_COUNT + 1][6] = {{false}};
    if (board == NULL) {
        return false;
    }

    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &board->cells[row][column];
            if (cell->ship_id == 0) {
                continue;
            }
            if (cell->ship_id > SHIP_COUNT ||
                cell->section_index == 0 ||
                cell->section_index > board_get_ship_length(cell->ship_id) ||
                sections_seen[cell->ship_id][cell->section_index]) {
                return false;
            }
            sections_seen[cell->ship_id][cell->section_index] = true;
            ++section_counts[cell->ship_id];
        }
    }

    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        const uint8_t expected_length = board_get_ship_length(ship_id);
        if (section_counts[ship_id] != expected_length) {
            return false;
        }
        for (uint8_t section = 1; section <= expected_length; ++section) {
            if (!sections_seen[ship_id][section]) {
                return false;
            }
        }
    }
    return true;
}

GameActionResult game_start(
    GameState *game,
    Difficulty difficulty,
    unsigned int requested_seed
)
{
    if (game == NULL) {
        return GAME_ACTION_INVALID_ARGUMENT;
    }
    if (difficulty < DIFFICULTY_TRAINING_SIM ||
        difficulty > DIFFICULTY_TITAN_PROTOCOL) {
        return GAME_ACTION_INVALID_DIFFICULTY;
    }

    game_initialize(game);
    game->difficulty = difficulty;
    game->actual_seed = requested_seed == 0
        ? (unsigned int)time(NULL)
        : requested_seed;
    util_seed_random(game->actual_seed);
    initialize_ships(game->player_ships);
    initialize_ships(game->computer_ships);

    if (!place_computer_fleet(game) ||
        !board_has_complete_fleet(&game->computer_board)) {
        game_initialize(game);
        return GAME_ACTION_INTERNAL_ERROR;
    }

    game->phase = GAME_PHASE_PLACEMENT;
    (void)snprintf(
        game->last_message,
        sizeof(game->last_message),
        "Seed %u initialized. Deploy your fleet.",
        game->actual_seed
    );
    return GAME_ACTION_OK;
}

static bool is_ship_placed(const Board *board, uint8_t ship_id)
{
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (board->cells[row][column].ship_id == ship_id) {
                return true;
            }
        }
    }
    return false;
}

static GameActionResult translate_board_result(BoardResult result)
{
    switch (result) {
        case BOARD_RESULT_OK:
            return GAME_ACTION_OK;
        case BOARD_RESULT_INVALID_ARGUMENT:
            return GAME_ACTION_INVALID_ARGUMENT;
        case BOARD_RESULT_INVALID_SHIP_ID:
            return GAME_ACTION_INVALID_SHIP_ID;
        case BOARD_RESULT_INVALID_DIRECTION:
            return GAME_ACTION_INVALID_DIRECTION;
        case BOARD_RESULT_OUT_OF_BOUNDS:
            return GAME_ACTION_OUT_OF_BOUNDS;
        case BOARD_RESULT_OVERLAP:
            return GAME_ACTION_OVERLAP;
        case BOARD_RESULT_SHIP_ALREADY_PLACED:
            return GAME_ACTION_SHIP_ALREADY_PLACED;
        case BOARD_RESULT_ALREADY_TARGETED:
            return GAME_ACTION_ALREADY_TARGETED;
        case BOARD_RESULT_INVALID_BOARD_STATE:
            return GAME_ACTION_INTERNAL_ERROR;
    }
    return GAME_ACTION_INTERNAL_ERROR;
}

GameActionResult game_place_player_ship(
    GameState *game,
    uint8_t ship_id,
    int start_row,
    int start_column,
    ShipDirection direction
)
{
    if (game == NULL) {
        return GAME_ACTION_INVALID_ARGUMENT;
    }
    if (game->phase != GAME_PHASE_PLACEMENT) {
        return GAME_ACTION_INVALID_PHASE;
    }

    const GameActionResult result = translate_board_result(
        board_place_ship(
            &game->player_board,
            ship_id,
            start_row,
            start_column,
            direction
        )
    );
    if (result != GAME_ACTION_OK) {
        return result;
    }

    if (ship_id == 0 || ship_id > SHIP_COUNT) {
        return GAME_ACTION_INTERNAL_ERROR;
    }
    game->player_ships[ship_id - 1].id = ship_id;
    game->player_ships[ship_id - 1].length = board_get_ship_length(ship_id);

    bool all_placed = true;
    for (uint8_t current_ship = 1; current_ship <= SHIP_COUNT; ++current_ship) {
        if (!is_ship_placed(&game->player_board, current_ship)) {
            all_placed = false;
            break;
        }
    }

    if (all_placed) {
        game->phase = GAME_PHASE_COMBAT;
        game->current_turn = GAME_TURN_PLAYER;
        game->started_at = time(NULL);
        (void)snprintf(
            game->last_message,
            sizeof(game->last_message),
            "Fleet deployed. Combat begins."
        );
    } else {
        (void)snprintf(
            game->last_message,
            sizeof(game->last_message),
            "%s deployed.",
            board_get_ship_name(ship_id)
        );
    }
    return GAME_ACTION_OK;
}

static void copy_ai_observation(
    const GameState *game,
    AiObservation *observation
)
{
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            observation->cells[row][column] =
                game->player_board.cells[row][column].status;
            observation->known_sunk_cells[row][column] =
                game->ai_known_sunk_cells[row][column];
        }
    }
    for (size_t index = 0; index < SHIP_COUNT; ++index) {
        observation->known_sunk_ships[index] =
            game->ai_known_sunk_ships[index];
    }
}

static void remember_sunk_player_ship(GameState *game, const Ship *ship)
{
    if (game == NULL || ship == NULL || ship->id == 0 ||
        ship->id > SHIP_COUNT) {
        return;
    }

    game->ai_known_sunk_ships[ship->id - 1] = true;
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &game->player_board.cells[row][column];
            if (cell->ship_id == ship->id) {
                game->ai_known_sunk_cells[row][column] = true;
            }
        }
    }
}

GameActionResult game_fire_player(GameState *game, int row, int column)
{
    if (game == NULL) {
        return GAME_ACTION_INVALID_ARGUMENT;
    }
    if (game->phase != GAME_PHASE_COMBAT ||
        game->current_turn != GAME_TURN_PLAYER) {
        return GAME_ACTION_INVALID_PHASE;
    }

    CellStatus player_shot_status;
    Ship *player_sunk_ship = NULL;
    const BoardResult player_shot_result = board_register_shot(
        &game->computer_board,
        game->computer_ships,
        row,
        column,
        &player_shot_status,
        &player_sunk_ship
    );
    if (player_shot_result != BOARD_RESULT_OK) {
        return translate_board_result(player_shot_result);
    }
    ++game->player_shots_fired;

    char player_message[80];
    if (player_shot_status == CELL_HIT) {
        if (player_sunk_ship != NULL) {
            (void)snprintf(
                player_message,
                sizeof(player_message),
                "Direct hit; %s sunk.",
                board_get_ship_name(player_sunk_ship->id)
            );
        } else {
            (void)snprintf(player_message, sizeof(player_message), "Direct hit.");
        }
    } else {
        (void)snprintf(player_message, sizeof(player_message), "Splash.");
    }

    if (board_are_all_ships_sunk(game->computer_ships)) {
        game->result = GAME_RESULT_PLAYER_WIN;
        game->phase = GAME_PHASE_FINISHED;
        (void)snprintf(
            game->last_message,
            sizeof(game->last_message),
            "%s All hostile ships destroyed. Victory.",
            player_message
        );
        return GAME_ACTION_OK;
    }

    game->current_turn = GAME_TURN_COMPUTER;
    AiObservation observation;
    copy_ai_observation(game, &observation);
    int computer_row;
    int computer_column;
    if (!ai_choose_target(
            &observation,
            game->difficulty,
            &computer_row,
            &computer_column
        )) {
        game->current_turn = GAME_TURN_PLAYER;
        return GAME_ACTION_INTERNAL_ERROR;
    }

    CellStatus computer_shot_status;
    Ship *computer_sunk_ship = NULL;
    const BoardResult computer_shot_result = board_register_shot(
        &game->player_board,
        game->player_ships,
        computer_row,
        computer_column,
        &computer_shot_status,
        &computer_sunk_ship
    );
    if (computer_shot_result != BOARD_RESULT_OK) {
        game->current_turn = GAME_TURN_PLAYER;
        return GAME_ACTION_INTERNAL_ERROR;
    }
    ++game->computer_shots_fired;

    char computer_message[80];
    if (computer_shot_status == CELL_HIT) {
        if (computer_sunk_ship != NULL) {
            remember_sunk_player_ship(game, computer_sunk_ship);
            (void)snprintf(
                computer_message,
                sizeof(computer_message),
                "Computer hit at row %d, column %d and sank your %s.",
                computer_row + 1,
                computer_column + 1,
                board_get_ship_name(computer_sunk_ship->id)
            );
        } else {
            (void)snprintf(
                computer_message,
                sizeof(computer_message),
                "Computer hit at row %d, column %d.",
                computer_row + 1,
                computer_column + 1
            );
        }
    } else {
        (void)snprintf(
            computer_message,
            sizeof(computer_message),
            "Computer missed at row %d, column %d.",
            computer_row + 1,
            computer_column + 1
        );
    }

    if (board_are_all_ships_sunk(game->player_ships)) {
        game->result = GAME_RESULT_COMPUTER_WIN;
        game->phase = GAME_PHASE_FINISHED;
        (void)snprintf(
            game->last_message,
            sizeof(game->last_message),
            "%s %s All friendly ships lost. Defeat.",
            player_message,
            computer_message
        );
    } else {
        game->current_turn = GAME_TURN_PLAYER;
        (void)snprintf(
            game->last_message,
            sizeof(game->last_message),
            "%s %s",
            player_message,
            computer_message
        );
    }
    return GAME_ACTION_OK;
}
