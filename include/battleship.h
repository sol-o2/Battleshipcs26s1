#ifndef BATTLESHIP_H
#define BATTLESHIP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define BOARD_ROWS 10
#define BOARD_COLUMNS 10
#define BOARD_SIZE BOARD_ROWS
#define SHIP_COUNT 5
#define TOTAL_SHIP_SECTIONS 17
#define GAME_MESSAGE_CAPACITY 256

typedef enum {
    CELL_UNTOUCHED = 0,
    CELL_HIT = 1,
    CELL_MISS = 2
} CellStatus;

typedef enum {
    SHIP_DIRECTION_NORTH = 0,
    SHIP_DIRECTION_SOUTH = 1,
    SHIP_DIRECTION_WEST = 2,
    SHIP_DIRECTION_EAST = 3
} ShipDirection;

typedef enum {
    SHIP_AIRCRAFT_CARRIER = 1,
    SHIP_BATTLESHIP = 2,
    SHIP_CRUISER = 3,
    SHIP_SUBMARINE = 4,
    SHIP_DESTROYER = 5
} ShipId;

typedef enum {
    GAME_PHASE_DEPLOYMENT = 0,
    GAME_PHASE_PLACEMENT,
    GAME_PHASE_COMBAT,
    GAME_PHASE_FINISHED
} GamePhase;

typedef enum {
    GAME_RESULT_NONE = 0,
    GAME_RESULT_PLAYER_WIN,
    GAME_RESULT_COMPUTER_WIN
} GameResult;

typedef enum {
    DIFFICULTY_TRAINING_SIM = 1,
    DIFFICULTY_CERTIFIED_GRUNT = 2,
    DIFFICULTY_PILOT = 3,
    DIFFICULTY_PREDATOR = 4,
    DIFFICULTY_TITAN_PROTOCOL = 5
} Difficulty;

typedef enum {
    GAME_TURN_PLAYER = 0,
    GAME_TURN_COMPUTER
} GameTurn;

typedef struct {
    uint8_t ship_id;
    uint8_t section_index;
    CellStatus status;
} Cell;

typedef struct {
    Cell cells[BOARD_ROWS][BOARD_COLUMNS];
} Board;

typedef struct {
    uint8_t id;
    uint8_t length;
    uint8_t sections_hit;
    bool sunk;
} Ship;

typedef struct {
    Board player_board;
    Board computer_board;
    Ship player_ships[SHIP_COUNT];
    Ship computer_ships[SHIP_COUNT];
    bool ai_known_sunk_ships[SHIP_COUNT];
    bool ai_known_sunk_cells[BOARD_ROWS][BOARD_COLUMNS];
    Difficulty difficulty;
    unsigned int actual_seed;
    unsigned int player_shots_fired;
    unsigned int computer_shots_fired;
    time_t started_at;
    GamePhase phase;
    GameResult result;
    GameTurn current_turn;
    char last_message[GAME_MESSAGE_CAPACITY];
} GameState;

#endif
