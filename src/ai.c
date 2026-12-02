#include "ai.h"

#include "board.h"
#include "util.h"

#include <stdlib.h>

typedef struct {
    int row;
    int column;
} Coordinate;

static bool is_unshot(const AiObservation *observation, int row, int column)
{
    return board_is_coordinate_valid(row, column) &&
           observation->cells[row][column] == CELL_UNTOUCHED;
}

static bool is_active_hit(
    const AiObservation *observation,
    int row,
    int column
)
{
    return observation->cells[row][column] == CELL_HIT &&
           !observation->known_sunk_cells[row][column];
}

static bool choose_from_coordinates(
    const Coordinate *coordinates,
    size_t count,
    int *row,
    int *column
)
{
    if (count == 0) {
        return false;
    }

    unsigned int selected_index;
    (void)util_random_bounded((unsigned int)count, &selected_index);
    const Coordinate selected = coordinates[selected_index];
    *row = selected.row;
    *column = selected.column;
    return true;
}

static bool choose_random_unshot(
    const AiObservation *observation,
    bool checkerboard_only,
    int *row,
    int *column
)
{
    Coordinate candidates[BOARD_ROWS * BOARD_COLUMNS];
    size_t count = 0;

    for (int candidate_row = 0; candidate_row < BOARD_ROWS; ++candidate_row) {
        for (int candidate_column = 0;
             candidate_column < BOARD_COLUMNS;
             ++candidate_column) {
            if (is_unshot(observation, candidate_row, candidate_column) &&
                (!checkerboard_only ||
                 (candidate_row + candidate_column) % 2 == 0)) {
                candidates[count++] = (Coordinate){
                    candidate_row, candidate_column
                };
            }
        }
    }

    if (count == 0 && checkerboard_only) {
        return choose_random_unshot(observation, false, row, column);
    }
    return choose_from_coordinates(candidates, count, row, column);
}

static bool choose_adjacent_to_hits(
    const AiObservation *observation,
    bool orientation_aware,
    int *row,
    int *column
)
{
    static const int row_offsets[] = {-1, 1, 0, 0};
    static const int column_offsets[] = {0, 0, -1, 1};
    int scores[BOARD_ROWS][BOARD_COLUMNS] = {{0}};
    int highest_score = 0;

    for (int hit_row = 0; hit_row < BOARD_ROWS; ++hit_row) {
        for (int hit_column = 0; hit_column < BOARD_COLUMNS; ++hit_column) {
            if (!is_active_hit(observation, hit_row, hit_column)) {
                continue;
            }

            for (size_t direction = 0; direction < 4; ++direction) {
                const int target_row = hit_row + row_offsets[direction];
                const int target_column =
                    hit_column + column_offsets[direction];
                if (target_row < 0 || target_row >= BOARD_ROWS ||
                    target_column < 0 || target_column >= BOARD_COLUMNS) {
                    continue;
                }
                if (observation->cells[target_row][target_column] !=
                    CELL_UNTOUCHED) {
                    continue;
                }

                int score = 1;
                if (orientation_aware) {
                    const bool horizontal = row_offsets[direction] == 0;
                    const int line = horizontal ? hit_row : hit_column;
                    const int position =
                        horizontal ? target_column : target_row;
                    const int line_limit =
                        horizontal ? BOARD_COLUMNS : BOARD_ROWS;

                    for (int other = 0; other < line_limit; ++other) {
                        const int other_row = horizontal ? line : other;
                        const int other_column = horizontal ? other : line;
                        if (is_active_hit(
                                observation, other_row, other_column
                            )) {
                            score += 2;
                        }
                    }

                    if (position == 0 || position == line_limit - 1) {
                        score += 1;
                    }
                }
                scores[target_row][target_column] += score;
                if (scores[target_row][target_column] > highest_score) {
                    highest_score = scores[target_row][target_column];
                }
            }
        }
    }

    if (highest_score == 0) {
        return false;
    }

    Coordinate candidates[BOARD_ROWS * BOARD_COLUMNS];
    size_t count = 0;
    for (int candidate_row = 0; candidate_row < BOARD_ROWS; ++candidate_row) {
        for (int candidate_column = 0;
             candidate_column < BOARD_COLUMNS;
             ++candidate_column) {
            if (scores[candidate_row][candidate_column] == highest_score) {
                candidates[count++] = (Coordinate){
                    candidate_row, candidate_column
                };
            }
        }
    }
    return choose_from_coordinates(candidates, count, row, column);
}

#define AI_MAX_HEAT_LAYOUTS 512
#define AI_MAX_HEAT_SEARCH_NODES 150000

typedef struct {
    const AiObservation *observation;
    uint8_t ship_lengths[SHIP_COUNT];
    size_t ship_count;
    bool occupied[BOARD_ROWS][BOARD_COLUMNS];
    unsigned int heat[BOARD_ROWS][BOARD_COLUMNS];
    size_t layouts_found;
    size_t search_nodes;
} HeatSearch;

static bool placement_is_possible(
    const HeatSearch *search,
    uint8_t ship_length,
    int start_row,
    int start_column,
    bool vertical
)
{
    for (uint8_t section = 0; section < ship_length; ++section) {
        const int row = start_row + (vertical ? section : 0);
        const int column = start_column + (vertical ? 0 : section);
        if (!board_is_coordinate_valid(row, column) ||
            search->occupied[row][column] ||
            search->observation->cells[row][column] == CELL_MISS ||
            search->observation->known_sunk_cells[row][column]) {
            return false;
        }
    }
    return true;
}

static void set_placement_occupied(
    HeatSearch *search,
    uint8_t ship_length,
    int start_row,
    int start_column,
    bool vertical,
    bool occupied
)
{
    for (uint8_t section = 0; section < ship_length; ++section) {
        const int row = start_row + (vertical ? section : 0);
        const int column = start_column + (vertical ? 0 : section);
        search->occupied[row][column] = occupied;
    }
}

static bool all_active_hits_are_covered(const HeatSearch *search)
{
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (is_active_hit(search->observation, row, column) &&
                !search->occupied[row][column]) {
                return false;
            }
        }
    }
    return true;
}

static void accumulate_heat_layout(HeatSearch *search)
{
    if (!all_active_hits_are_covered(search)) {
        return;
    }
    ++search->layouts_found;
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (search->occupied[row][column] &&
                search->observation->cells[row][column] == CELL_UNTOUCHED) {
                ++search->heat[row][column];
            }
        }
    }
}

static void search_heat_layouts(HeatSearch *search, size_t ship_index)
{
    if (search->layouts_found >= AI_MAX_HEAT_LAYOUTS ||
        search->search_nodes >= AI_MAX_HEAT_SEARCH_NODES) {
        return;
    }
    if (ship_index == search->ship_count) {
        accumulate_heat_layout(search);
        return;
    }

    const uint8_t ship_length = search->ship_lengths[ship_index];
    const size_t placements_per_orientation =
        BOARD_ROWS * BOARD_COLUMNS;
    const size_t total_placements = placements_per_orientation * 2;
    unsigned int random_offset;
    (void)util_random_bounded(
        (unsigned int)total_placements, &random_offset
    );
    const size_t offset = random_offset;
    for (size_t candidate = 0; candidate < total_placements; ++candidate) {
        if (search->layouts_found >= AI_MAX_HEAT_LAYOUTS ||
            search->search_nodes >= AI_MAX_HEAT_SEARCH_NODES) {
            return;
        }
        ++search->search_nodes;
        const size_t placement_index =
            (candidate + offset) % total_placements;
        const bool vertical = placement_index >= placements_per_orientation;
        const size_t position = placement_index % placements_per_orientation;
        const int start_row = (int)(position / BOARD_COLUMNS);
        const int start_column = (int)(position % BOARD_COLUMNS);
        if (!placement_is_possible(
                search,
                ship_length,
                start_row,
                start_column,
                vertical
            )) {
            continue;
        }

        set_placement_occupied(
            search, ship_length, start_row, start_column, vertical, true
        );
        search_heat_layouts(search, ship_index + 1);
        set_placement_occupied(
            search, ship_length, start_row, start_column, vertical, false
        );
    }
}

static bool choose_probability_target(
    const AiObservation *observation,
    int *row,
    int *column
)
{
    HeatSearch search = {0};
    search.observation = observation;
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        if (!observation->known_sunk_ships[ship_id - 1]) {
            search.ship_lengths[search.ship_count++] =
                board_get_ship_length(ship_id);
        }
    }
    search_heat_layouts(&search, 0);

    unsigned int highest_score = 0;
    for (int candidate_row = 0; candidate_row < BOARD_ROWS; ++candidate_row) {
        for (int candidate_column = 0;
             candidate_column < BOARD_COLUMNS;
             ++candidate_column) {
            if (is_unshot(observation, candidate_row, candidate_column) &&
                 search.heat[candidate_row][candidate_column] > highest_score) {
                 highest_score = search.heat[candidate_row][candidate_column];
            }
        }
    }

    if (highest_score == 0) {
        return false;
    }

    Coordinate candidates[BOARD_ROWS * BOARD_COLUMNS];
    size_t count = 0;
    for (int candidate_row = 0; candidate_row < BOARD_ROWS; ++candidate_row) {
        for (int candidate_column = 0;
             candidate_column < BOARD_COLUMNS;
             ++candidate_column) {
            if (is_unshot(observation, candidate_row, candidate_column) &&
                 search.heat[candidate_row][candidate_column] == highest_score) {
                candidates[count++] = (Coordinate){
                    candidate_row, candidate_column
                };
            }
        }
    }
    return choose_from_coordinates(candidates, count, row, column);
}

bool ai_choose_target(
    const AiObservation *observation,
    Difficulty difficulty,
    int *row,
    int *column
)
{
    if (observation == NULL || row == NULL || column == NULL ||
        difficulty < DIFFICULTY_TRAINING_SIM ||
        difficulty > DIFFICULTY_TITAN_PROTOCOL) {
        return false;
    }

    switch (difficulty) {
        case DIFFICULTY_TRAINING_SIM:
            return choose_random_unshot(observation, false, row, column);
        case DIFFICULTY_CERTIFIED_GRUNT:
            return choose_random_unshot(observation, true, row, column);
        case DIFFICULTY_PILOT:
            if (choose_adjacent_to_hits(observation, false, row, column)) {
                return true;
            }
            return choose_random_unshot(observation, true, row, column);
        case DIFFICULTY_PREDATOR:
            if (choose_adjacent_to_hits(observation, true, row, column)) {
                return true;
            }
            return choose_random_unshot(observation, true, row, column);
        case DIFFICULTY_TITAN_PROTOCOL:
            if (choose_probability_target(observation, row, column)) {
                return true;
            }
            return choose_random_unshot(observation, true, row, column);
    }

    return false;
}
