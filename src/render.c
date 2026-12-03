#include "render.h"

#include "board.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define APPEND(expression) \
    do { \
        if (!(expression)) { \
            return false; \
        } \
    } while (0)

static bool append_document_start(
    StringBuffer *output,
    const char *title,
    bool include_interaction_script
)
{
    APPEND(string_buffer_append(
        output,
        "<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
    ));
    APPEND(string_buffer_append(output, "<title>"));
    APPEND(string_buffer_append_html_escaped(output, title));
    APPEND(string_buffer_append(
        output,
        "</title><link rel=\"stylesheet\" href=\"/style.css\">"
    ));
    if (include_interaction_script) {
        APPEND(string_buffer_append(
            output,
            "<script src=\"/app.js\" defer></script>"
        ));
    }
    APPEND(string_buffer_append(
        output,
        "</head><body>"
        "<header class=\"topbar\"><a class=\"brand\" href=\"/\">"
        "<span class=\"brand-mark\" aria-hidden=\"true\">FC</span>"
        "<span class=\"brand-copy\"><strong>FRONTIER COMMAND</strong>"
        "<small>FLEET TACTICAL SYSTEMS</small></span></a>"
        "<span class=\"topbar-status\"><i class=\"status-light\" "
        "aria-hidden=\"true\"></i><span>LOCAL LINK / 127.0.0.1</span>"
        "<b>READY</b></span></header>"
        "<main class=\"page-shell\">"
    ));
    return true;
}

static bool append_document_end(StringBuffer *output)
{
    return string_buffer_append(
        output,
        "</main><footer><span>FRONTIER COMMAND</span>"
        "<span>LOCAL SIMULATION // ALL SYSTEMS NOMINAL</span>"
        "</footer></body></html>"
    );
}

static bool append_notice(
    StringBuffer *output,
    const char *notice,
    const char *fallback
)
{
    if (notice == NULL || notice[0] == '\0') {
        notice = fallback;
    }
    if (notice == NULL || notice[0] == '\0') {
        return true;
    }
    APPEND(string_buffer_append(
        output,
        "<p class=\"notice\" role=\"status\"><span class=\"notice-mark\" "
        "aria-hidden=\"true\">!</span><span>"
    ));
    APPEND(string_buffer_append_html_escaped(output, notice));
    APPEND(string_buffer_append(output, "</span></p>"));
    return true;
}

static bool append_ship_select(StringBuffer *output, const Board *board)
{
    APPEND(string_buffer_append(
        output,
        "<label class=\"field-control ship-select\">Vessel designation"
        "<select name=\"ship_id\" "
        "id=\"ship-select\" required>"
    ));
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        bool placed = false;
        for (int row = 0; row < BOARD_ROWS && !placed; ++row) {
            for (int column = 0; column < BOARD_COLUMNS; ++column) {
                if (board->cells[row][column].ship_id == ship_id) {
                    placed = true;
                    break;
                }
            }
        }
        if (!placed) {
            APPEND(string_buffer_append_format(
                output,
                "<option value=\"%u\" data-ship-name=\"%s\" "
                "data-ship-length=\"%u\">%s (%u sections)</option>",
                (unsigned int)ship_id,
                board_get_ship_name(ship_id),
                (unsigned int)board_get_ship_length(ship_id),
                board_get_ship_name(ship_id),
                (unsigned int)board_get_ship_length(ship_id)
            ));
        }
    }
    APPEND(string_buffer_append(output, "</select></label>"));
    return true;
}

static bool board_contains_ship(const Board *board, uint8_t ship_id)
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

static unsigned int board_count_placed_ships(const Board *board)
{
    unsigned int count = 0;
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        if (board_contains_ship(board, ship_id)) {
            ++count;
        }
    }
    return count;
}

static bool append_coordinate_select(StringBuffer *output, const char *name)
{
    APPEND(string_buffer_append_format(
        output,
        "<label class=\"field-control coordinate-select\">%s <select name=\"%s\" "
        "id=\"%s-select\" required>",
        strcmp(name, "row") == 0 ? "ROW" : "COLUMN",
        name,
        name
    ));
    for (unsigned int coordinate = 0; coordinate < BOARD_ROWS; ++coordinate) {
        APPEND(string_buffer_append_format(
            output,
            "<option value=\"%u\">%02u</option>",
            coordinate,
            coordinate + 1
        ));
    }
    APPEND(string_buffer_append(output, "</select></label>"));
    return true;
}

static bool append_placement_board(
    StringBuffer *output,
    const Board *board
)
{
    APPEND(string_buffer_append(
        output,
        "<div class=\"board-wrap\"><table class=\"board placement-board\" "
        "data-placement-board aria-label=\"Fleet placement grid\">"
        "<thead><tr><th></th>"
    ));
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        APPEND(string_buffer_append_format(
            output, "<th>%c</th>", 'A' + column
        ));
    }
    APPEND(string_buffer_append(output, "</tr></thead><tbody>"));
    for (int row = 0; row < BOARD_ROWS; ++row) {
        APPEND(string_buffer_append_format(
            output, "<tr><th>%02d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &board->cells[row][column];
            if (cell->ship_id == 0) {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"water\"><button type=\"button\" "
                    "class=\"placement-cell\" data-row=\"%d\" "
                    "data-column=\"%d\" aria-label=\"Set placement origin "
                    "to row %02d, column %c\"><span aria-hidden=\"true\">"
                    "+</span></button></td>",
                    row,
                    column,
                    row + 1,
                    'A' + column
                ));
            } else {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"friendly-ship\"><button type=\"button\" "
                    "class=\"placement-cell occupied\" data-row=\"%d\" "
                    "data-column=\"%d\" aria-label=\"Ship %s at row %02d, "
                    "column %c; select as placement origin\"><span "
                    "aria-hidden=\"true\">%u</span></button></td>",
                    row,
                    column,
                    board_get_ship_name(cell->ship_id),
                    row + 1,
                    'A' + column,
                    (unsigned int)cell->ship_id
                ));
            }
        }
        APPEND(string_buffer_append(output, "</tr>"));
    }
    APPEND(string_buffer_append(output, "</tbody></table></div>"));
    return true;
}

static bool append_friendly_board(StringBuffer *output, const Board *board)
{
    APPEND(string_buffer_append(
        output,
        "<div class=\"board-wrap\"><table class=\"board friendly-board\" "
        "aria-label=\"Friendly territory\"><thead><tr><th></th>"
    ));
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        APPEND(string_buffer_append_format(
            output, "<th>%c</th>", 'A' + column
        ));
    }
    APPEND(string_buffer_append(output, "</tr></thead><tbody>"));
    for (int row = 0; row < BOARD_ROWS; ++row) {
        APPEND(string_buffer_append_format(
            output, "<tr><th>%02d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &board->cells[row][column];
            if (cell->status == CELL_HIT) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"shot-hit incoming-hit\" title=\"Computer hit\">"
                    "<span class=\"shot-marker\" aria-label=\"Computer hit\">X"
                    "</span></td>"
                ));
            } else if (cell->status == CELL_MISS) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"shot-miss incoming-miss\" title=\"Computer miss\">"
                    "<span class=\"shot-marker\" aria-label=\"Computer miss\">O"
                    "</span></td>"
                ));
            } else if (cell->ship_id != 0) {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"friendly-ship\"><span class=\"ship-marker\">%u</span></td>",
                    (unsigned int)cell->ship_id
                ));
            } else {
                APPEND(string_buffer_append(
                    output, "<td class=\"water\"><span>.</span></td>"
                ));
            }
        }
        APPEND(string_buffer_append(output, "</tr>"));
    }
    APPEND(string_buffer_append(output, "</tbody></table></div>"));
    return true;
}

static bool append_hostile_board(
    StringBuffer *output,
    const GameState *game
)
{
    const bool accepting_shots = game->phase == GAME_PHASE_COMBAT;
    APPEND(string_buffer_append(
        output,
        "<div class=\"board-wrap\"><table class=\"board hostile-board\" "
        "aria-label=\"Hostile territory\"><thead><tr><th></th>"
    ));
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        APPEND(string_buffer_append_format(
            output, "<th>%c</th>", 'A' + column
        ));
    }
    APPEND(string_buffer_append(output, "</tr></thead><tbody>"));
    for (int row = 0; row < BOARD_ROWS; ++row) {
        APPEND(string_buffer_append_format(
            output, "<tr><th>%02d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &game->computer_board.cells[row][column];
            if (cell->status == CELL_HIT) {
                const bool ship_is_sunk =
                    cell->ship_id > 0 &&
                    cell->ship_id <= SHIP_COUNT &&
                    game->computer_ships[cell->ship_id - 1].sunk;
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"shot-hit outgoing-hit%s\" title=\"%s\">"
                    "<span class=\"shot-marker\" aria-label=\"%s\">%s"
                    "</span></td>",
                    ship_is_sunk ? " sunk-contact" : "",
                    ship_is_sunk ? "Confirmed sunk vessel" : "Player hit",
                    ship_is_sunk ? "Sunk vessel section" : "Player hit",
                    ship_is_sunk ? "S" : "X"
                ));
            } else if (cell->status == CELL_MISS) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"shot-miss outgoing-miss\" title=\"Player miss\">"
                    "<span class=\"shot-marker\" aria-label=\"Player miss\">O"
                    "</span></td>"
                ));
            } else if (accepting_shots) {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"target\"><form method=\"post\" action=\"/fire\">"
                    "<input type=\"hidden\" name=\"row\" value=\"%d\">"
                    "<input type=\"hidden\" name=\"column\" value=\"%d\">"
                    "<button aria-label=\"Fire at sector %02d-%c\" "
                    "title=\"Fire at sector %02d-%c\"><span "
                    "aria-hidden=\"true\">+</span></button></form></td>",
                    row,
                    column,
                    row + 1,
                    'A' + column,
                    row + 1,
                    'A' + column
                ));
            } else {
                APPEND(string_buffer_append(
                    output, "<td class=\"water\"><span>.</span></td>"
                ));
            }
        }
        APPEND(string_buffer_append(output, "</tr>"));
    }
    APPEND(string_buffer_append(output, "</tbody></table></div>"));
    return true;
}

static const char *difficulty_name(Difficulty difficulty)
{
    switch (difficulty) {
        case DIFFICULTY_TRAINING_SIM:
            return "Training Sim";
        case DIFFICULTY_CERTIFIED_GRUNT:
            return "Certified Grunt";
        case DIFFICULTY_PILOT:
            return "Pilot";
        case DIFFICULTY_PREDATOR:
            return "Predator";
        case DIFFICULTY_TITAN_PROTOCOL:
            return "Titan Protocol";
    }
    return "Unknown";
}

static bool append_fleet_manifest(
    StringBuffer *output,
    const Board *board
)
{
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        const unsigned int length = board_get_ship_length(ship_id);
        const char *name = board_get_ship_name(ship_id);
        if (board_contains_ship(board, ship_id)) {
            APPEND(string_buffer_append_format(
                output,
                "<div class=\"fleet-row deployed\" aria-label=\"%s, "
                "%u sections, deployed\"><span class=\"ship-card-id\">%02u"
                "</span><span class=\"ship-card-name\">%s</span>"
                "<span class=\"ship-card-length\">%u SECTIONS</span>"
                "<span class=\"ship-card-status\">ON GRID</span></div>",
                name,
                length,
                (unsigned int)ship_id,
                name,
                length
            ));
        } else {
            APPEND(string_buffer_append_format(
                output,
                "<button type=\"button\" class=\"fleet-row fleet-ship-card\" "
                "draggable=\"true\" data-ship-card data-ship-id=\"%u\" "
                "data-ship-name=\"%s\" data-ship-length=\"%u\" "
                "aria-label=\"Select %s, %u sections\" aria-pressed=\"false\">"
                "<span class=\"ship-card-id\">%02u</span>"
                "<span class=\"ship-card-name\">%s</span>"
                "<span class=\"ship-card-length\">%u SECTIONS</span>"
                "<span class=\"ship-card-status\">READY</span></button>",
                (unsigned int)ship_id,
                name,
                length,
                name,
                length,
                (unsigned int)ship_id,
                name,
                length
            ));
        }
    }
    return true;
}

static unsigned long game_elapsed_seconds(const GameState *game)
{
    if (game->started_at == 0) {
        return 0;
    }
    const double elapsed = difftime(time(NULL), game->started_at);
    return elapsed > 0.0 ? (unsigned long)elapsed : 0;
}

static bool append_elapsed_readout(
    StringBuffer *output,
    unsigned long elapsed
)
{
    return string_buffer_append_format(
        output,
        "<strong class=\"telemetry-value\" data-elapsed-timer "
        "data-elapsed-seconds=\"%lu\">%02lu:%02lu</strong>",
        elapsed,
        elapsed / 60,
        elapsed % 60
    );
}

static bool append_mission_debrief(
    StringBuffer *output,
    const GameState *game,
    unsigned long elapsed
)
{
    const bool victory = game->result == GAME_RESULT_PLAYER_WIN;
    APPEND(string_buffer_append(
        output,
        victory
            ? "<section class=\"mission-debrief result-victory\" "
              "aria-labelledby=\"debrief-title\">"
            : "<section class=\"mission-debrief result-defeat\" "
              "aria-labelledby=\"debrief-title\">"
    ));
    APPEND(string_buffer_append(
        output,
        "<div class=\"debrief-heading\"><div><p class=\"eyebrow\">"
        "AFTER-ACTION REPORT / LOCAL SIMULATION</p><h2 id=\"debrief-title\">"
        "MISSION DEBRIEF</h2></div><strong class=\"result-stamp\">"
    ));
    APPEND(string_buffer_append(
        output,
        victory ? "MISSION SUCCESS" : "MISSION FAILED"
    ));
    APPEND(string_buffer_append(
        output,
        "</strong></div><div class=\"debrief-grid\">"
        "<div class=\"debrief-stat\"><small>ELAPSED TIME</small>"
    ));
    APPEND(append_elapsed_readout(output, elapsed));
    APPEND(string_buffer_append(
        output,
        "</div><div class=\"debrief-stat\"><small>TOTAL SHOTS</small>"
    ));
    APPEND(string_buffer_append_format(
        output,
        "<strong class=\"telemetry-value\">%03u</strong></div>",
        game->player_shots_fired + game->computer_shots_fired
    ));
    APPEND(string_buffer_append_format(
        output,
        "<div class=\"debrief-stat\"><small>FRIENDLY SHIPS SURVIVING</small>"
        "<strong class=\"telemetry-value\">%02u / %02u</strong></div>"
        "<div class=\"debrief-stat\"><small>HOSTILE SHIPS REMAINING</small>"
        "<strong class=\"telemetry-value\">%02u / %02u</strong></div>"
        "<div class=\"debrief-stat\"><small>SIMULATION SEED</small>"
        "<strong class=\"telemetry-value\">%u</strong></div>"
        "<div class=\"debrief-stat\"><small>THREAT PROFILE</small>"
        "<strong class=\"debrief-label\">",
        board_count_remaining_ships(game->player_ships),
        (unsigned int)SHIP_COUNT,
        board_count_remaining_ships(game->computer_ships),
        (unsigned int)SHIP_COUNT,
        game->actual_seed
    ));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(game->difficulty)
    ));
    APPEND(string_buffer_append(
        output,
        "</strong></div></div><form method=\"post\" action=\"/restart\">"
        "<button class=\"action-button\" type=\"submit\">"
        "INITIALIZE NEW SIMULATION <span aria-hidden=\"true\">&gt;</span>"
        "</button></form></section>"
    ));
    return true;
}

bool render_deployment_page(
    const GameState *game,
    const char *notice,
    StringBuffer *output
)
{
    if (output == NULL) {
        return false;
    }
    const Difficulty difficulty = game == NULL
        ? DIFFICULTY_TRAINING_SIM
        : game->difficulty;
    APPEND(append_document_start(
        output, "Frontier Command // Simulation Configuration", true
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"page-heading deployment-heading\">"
        "<p class=\"eyebrow\">FRONTIER COMMAND / FLEET TACTICAL SIMULATION</p>"
        "<h1>PREPARE FOR <em>DEPLOYMENT</em></h1>"
        "<p>Configure a local combat simulation, then deploy your fleet "
        "to the tactical grid.</p></section>"
        "<section class=\"terminal-status\" aria-label=\"Simulation status\">"
        "<div><small>SIMULATION LINK</small><strong><i class=\"status-light\" "
        "aria-hidden=\"true\"></i>STANDBY</strong></div>"
        "<div><small>OPERATOR</small><strong>LOCAL PILOT</strong></div>"
        "<div><small>FLEET CAPACITY</small><strong>05 VESSELS</strong></div>"
        "<div><small>NETWORK</small><strong>LOOPBACK / 127.0.0.1</strong></div>"
        "</section><section class=\"panel config-panel\">"
        "<div class=\"panel-heading section-heading\">"
        "<span class=\"section-index\">01</span><div><h2>Simulation "
        "configuration</h2><p>Set the encounter parameters before launch.</p>"
        "</div><span class=\"panel-code\">READY TO CONFIGURE</span></div>"
    ));
    APPEND(append_notice(output, notice, NULL));
    APPEND(string_buffer_append(
        output,
        "<form method=\"post\" action=\"/start\" class=\"config-form\">"
        "<div class=\"config-grid\"><div class=\"config-field\">"
        "<label class=\"field-label\" for=\"seed-input\">SIMULATION SEED"
        "</label><div class=\"input-with-unit\"><input id=\"seed-input\" "
        "type=\"number\" name=\"seed\" min=\"0\" max=\"4294967295\" "
        "value=\"0\" inputmode=\"numeric\" required>"
        "<span class=\"input-unit\">U32</span></div>"
        "<p class=\"field-help\"><strong>0</strong> selects a system-time seed. "
        "Any other unsigned integer is used directly.</p></div>"
        "<fieldset class=\"difficulty-field\"><legend class=\"field-label\">"
        "THREAT PROFILE</legend><div class=\"difficulty-readout\">"
        "<span class=\"difficulty-index\">"
    ));
    APPEND(string_buffer_append_format(output, "%02d", (int)difficulty));
    APPEND(string_buffer_append(
        output,
        "</span><output class=\"selected-difficulty\" data-difficulty-name>"
    ));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(difficulty)
    ));
    APPEND(string_buffer_append(
        output,
        "</output></div><input type=\"range\" id=\"difficulty-select\" "
        "name=\"difficulty\" min=\"1\" max=\"5\" step=\"1\" value=\""
    ));
    APPEND(string_buffer_append_format(output, "%d", (int)difficulty));
    APPEND(string_buffer_append(
        output,
        "\" class=\"difficulty-slider\" aria-label=\"Threat profile\" "
        "required><div class=\"difficulty-scale\">"
        "<span data-difficulty-step=\"1\">01 / TRAINING SIM</span>"
        "<span data-difficulty-step=\"2\">02 / CERTIFIED GRUNT</span>"
        "<span data-difficulty-step=\"3\">03 / PILOT</span>"
        "<span data-difficulty-step=\"4\">04 / PREDATOR</span>"
        "<span data-difficulty-step=\"5\">05 / TITAN PROTOCOL</span>"
        "</div></fieldset></div><div class=\"config-footer\">"
        "<p class=\"deployment-sequence\"><span>01 / CONFIGURE</span>"
        "<span>02 / DEPLOY FLEET</span><span>03 / ENGAGE</span></p>"
        "<button class=\"action-button\" type=\"submit\">"
        "AUTHORIZE DEPLOYMENT <span aria-hidden=\"true\">&gt;</span>"
        "</button></div></form></section>"
    ));
    APPEND(append_document_end(output));
    return true;
}

bool render_placement_page(
    const GameState *game,
    const char *notice,
    StringBuffer *output
)
{
    if (game == NULL || output == NULL) {
        return false;
    }
    const unsigned int placed_count =
        board_count_placed_ships(&game->player_board);
    uint8_t first_available_ship = 0;
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        if (!board_contains_ship(&game->player_board, ship_id)) {
            first_available_ship = ship_id;
            break;
        }
    }
    APPEND(append_document_start(
        output, "Frontier Command // Fleet Deployment", true
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"page-heading placement-heading\">"
        "<p class=\"eyebrow\">FLEET OPERATIONS / DEPLOYMENT PHASE</p>"
        "<h1>ASSIGN YOUR <em>FLEET</em></h1>"
        "<p>Select a hull, set its heading, then choose its origin on the "
        "friendly grid. All five vessels must be deployed to begin combat."
        "</p></section>"
    ));
    APPEND(append_notice(output, notice, game->last_message));
    APPEND(string_buffer_append(
        output,
        "<div class=\"placement-layout\">"
        "<section class=\"panel board-panel friendly-map\">"
        "<div class=\"panel-heading section-heading\">"
        "<span class=\"section-index\">01</span><div><h2>Friendly grid</h2>"
        "<p>10 × 10 / coordinate reference A-J, 01-10</p></div>"
        "<span class=\"side-designation friendly-designation\">"
        "DEFENSIVE ZONE</span></div>"
    ));
    APPEND(append_placement_board(output, &game->player_board));
    APPEND(string_buffer_append_format(
        output,
        "<div class=\"map-readout\"><span>FLEET DEPLOYED</span>"
        "<strong>%02u / %02u</strong><span>SELECT A CELL TO SET ORIGIN</span>"
        "</div></section><section class=\"panel manifest-panel\">"
        "<div class=\"panel-heading section-heading\">"
        "<span class=\"section-index\">02</span><div><h2>Deployment "
        "manifest</h2><p>Select vessel / inspect configuration</p></div>"
        "<span class=\"panel-code\">%02u / %02u ON GRID</span></div>"
        "<div class=\"manifest-columns\"><span></span>"
        "<span>VESSEL DESIGNATION</span>"
        "<span>HULL</span><span>STATUS</span></div><div class=\"fleet-rows\">",
        placed_count,
        (unsigned int)SHIP_COUNT,
        placed_count,
        (unsigned int)SHIP_COUNT
    ));
    APPEND(append_fleet_manifest(output, &game->player_board));
    APPEND(string_buffer_append(
        output,
        "</div><div class=\"selected-vessel\" aria-live=\"polite\">"
        "<span class=\"eyebrow\">SELECTED HULL</span><strong "
        "data-selected-ship>"
    ));
    if (first_available_ship == 0) {
        APPEND(string_buffer_append(output, "ALL VESSELS DEPLOYED"));
    } else {
        APPEND(string_buffer_append_html_escaped(
            output, board_get_ship_name(first_available_ship)
        ));
    }
    APPEND(string_buffer_append(
        output,
        "</strong><span><output data-selected-length>"
    ));
    if (first_available_ship == 0) {
        APPEND(string_buffer_append(output, "0"));
    } else {
        APPEND(string_buffer_append_format(
            output,
            "%u",
            (unsigned int)board_get_ship_length(first_available_ship)
        ));
    }
    APPEND(string_buffer_append(
        output,
        "</output> SECTIONS / ONE HULL PER DEPLOYMENT</span></div>"
        "<form method=\"post\" action=\"/place\" id=\"placement-form\" "
        "class=\"placement-form\"><div class=\"placement-fields\">"
    ));
    APPEND(append_ship_select(output, &game->player_board));
    APPEND(append_coordinate_select(output, "row"));
    APPEND(append_coordinate_select(output, "column"));
    APPEND(string_buffer_append(
        output,
        "<label class=\"field-control direction-select\" "
        "for=\"direction-select\">HEADING<select name=\"direction\" "
        "id=\"direction-select\" required>"
        "<option value=\"0\">NORTH</option><option value=\"1\">SOUTH</option>"
        "<option value=\"2\">WEST</option><option value=\"3\">EAST</option>"
        "</select></label></div><fieldset class=\"heading-controls\">"
        "<legend>ORIENTATION / <span data-heading-label>NORTH</span></legend>"
        "<button type=\"button\" data-heading=\"0\" aria-label=\"Face north "
        "(up arrow or W)\">↑</button>"
        "<button type=\"button\" data-heading=\"2\" aria-label=\"Face west "
        "(left arrow or A)\">←</button>"
        "<button type=\"button\" data-heading=\"3\" aria-label=\"Face east "
        "(right arrow or D)\">→</button>"
        "<button type=\"button\" data-heading=\"1\" aria-label=\"Face south "
        "(down arrow or S)\">↓</button>"
        "</fieldset><p class=\"placement-hint\">SELECT HULL / SET HEADING / "
        "PLACE ON GRID</p><button class=\"action-button\" type=\"submit\">"
        "CONFIRM DEPLOYMENT <span aria-hidden=\"true\">&gt;</span>"
        "</button></form></section></div>"
    ));
    APPEND(append_document_end(output));
    return true;
}

bool render_combat_page(
    const GameState *game,
    const char *notice,
    StringBuffer *output
)
{
    if (game == NULL || output == NULL) {
        return false;
    }
    const bool in_combat = game->phase == GAME_PHASE_COMBAT;
    const unsigned long elapsed = game_elapsed_seconds(game);
    const unsigned int friendly_remaining =
        board_count_remaining_ships(game->player_ships);
    const unsigned int hostile_remaining =
        board_count_remaining_ships(game->computer_ships);
    const unsigned int total_shots =
        game->player_shots_fired + game->computer_shots_fired;
    APPEND(append_document_start(
        output, "Frontier Command // Fleet Engagement", true
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"page-heading combat-heading\">"
        "<p class=\"eyebrow\">REMOTE FLEET LINK / OPERATIONS CHANNEL 01</p>"
        "<h1>FRONTIER <em>ENGAGEMENT</em></h1>"
        "<p>TACTICAL GRID / CONFIRM TARGET COORDINATES BEFORE FIRING</p>"
        "</section>"
    ));
    APPEND(append_notice(output, notice, game->last_message));
    APPEND(string_buffer_append(
        output,
        "<section class=\"operation-bar\" aria-label=\"Operation status\">"
        "<div class=\"operation-identity\"><span class=\"operation-marker\" "
        "aria-hidden=\"true\"></span><div><small>OPERATION</small>"
        "<strong>FRONTIER GRID</strong></div></div>"
        "<div><small>SIMULATION STATUS</small><strong class=\"operation-state "
    ));
    APPEND(string_buffer_append(
        output,
        in_combat ? "state-active\">ACTIVE" : "state-closed\">COMPLETE"
    ));
    APPEND(string_buffer_append(
        output,
        "</strong></div><div><small>CURRENT TURN</small><strong>"
    ));
    APPEND(string_buffer_append(
        output,
        in_combat
            ? (game->current_turn == GAME_TURN_PLAYER
                ? "PLAYER"
                : "COMPUTER")
            : "CLOSED"
    ));
    APPEND(string_buffer_append(
        output,
        "</strong></div><div><small>THREAT PROFILE</small><strong>"
    ));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(game->difficulty)
    ));
    APPEND(string_buffer_append(
        output,
        "</strong></div><div><small>SIMULATION SEED</small>"
        "<strong class=\"telemetry-value\">"
    ));
    APPEND(string_buffer_append_format(output, "%u", game->actual_seed));
    APPEND(string_buffer_append(
        output,
        "</strong></div></section>"
        "<section class=\"boards\" aria-label=\"Tactical battle grids\">"
        "<article class=\"panel board-panel friendly-map\">"
        "<div class=\"panel-heading board-heading\">"
        "<div><span class=\"side-designation friendly-designation\">"
        "FRIENDLY TERRITORY</span><h2>DEFENSIVE GRID</h2></div>"
        "<span class=\"board-index\">01 / 10 × 10</span></div>"
        "<div class=\"shot-legend\"><span><i class=\"legend-hit\">X</i> "
        "INCOMING IMPACT</span><span><i class=\"legend-miss\">O</i> "
        "INCOMING MISS</span></div>"
    ));
    APPEND(append_friendly_board(output, &game->player_board));
    APPEND(string_buffer_append(
        output,
        "<div class=\"board-caption\"><span>FRIENDLY HULLS</span>"
        "<span>CONTACT STATUS / CONFIRMED</span></div></article>"
        "<article class=\"panel board-panel hostile-map\">"
        "<div class=\"panel-heading board-heading\"><div>"
        "<span class=\"side-designation hostile-designation\">"
        "HOSTILE TERRITORY</span><h2>CONTACT GRID</h2></div>"
        "<span class=\"board-index\">02 / 10 × 10</span></div>"
        "<div class=\"shot-legend\"><span><i class=\"legend-hit\">X</i> "
        "PLAYER HIT</span><span><i class=\"legend-miss\">O</i> "
        "PLAYER MISS</span><span><i class=\"legend-sunk\">S</i> "
        "VESSEL SUNK</span></div>"
    ));
    APPEND(append_hostile_board(output, game));
    APPEND(string_buffer_append(
        output,
        "<div class=\"board-caption\"><span>UNCONFIRMED HULLS HIDDEN</span>"
        "<span>SELECT AN OPEN CELL TO FIRE</span></div></article></section>"
        "<section class=\"telemetry-strip\" aria-label=\"Combat telemetry\">"
        "<div class=\"telemetry-header\"><div><p class=\"eyebrow\">"
        "LIVE TELEMETRY</p><h2>ENGAGEMENT STATUS</h2></div>"
        "<span class=\"telemetry-link\"><i aria-hidden=\"true\"></i>"
    ));
    APPEND(string_buffer_append(
        output, in_combat ? "DATA LINK ACTIVE" : "RECORD LOCKED"
    ));
    APPEND(string_buffer_append(
        output,
        "</span></div><div class=\"telemetry-grid\">"
        "<div class=\"telemetry-cell\"><small>ELAPSED TIME</small>"
    ));
    APPEND(append_elapsed_readout(output, elapsed));
    APPEND(string_buffer_append(
        output,
        "</div><div class=\"telemetry-cell\"><small>TOTAL SHOTS</small>"
    ));
    APPEND(string_buffer_append_format(
        output,
        "<strong class=\"telemetry-value\">%03u</strong></div>"
        "<div class=\"telemetry-cell shot-readout\"><small>PLAYER SHOTS</small>"
        "<strong class=\"telemetry-value\">%03u</strong><span class=\"rounds\" "
        "aria-hidden=\"true\">",
        total_shots,
        game->player_shots_fired
    ));
    for (unsigned int shell = 0; shell < 10; ++shell) {
        APPEND(string_buffer_append(
            output,
            shell < game->player_shots_fired
                ? "<i class=\"round spent\"></i>"
                : "<i class=\"round\"></i>"
        ));
    }
    APPEND(string_buffer_append(
        output,
        "</span></div><div class=\"telemetry-cell\">"
        "<small>COMPUTER SHOTS</small><strong class=\"telemetry-value\">"
    ));
    APPEND(string_buffer_append_format(
        output,
        "%03u</strong></div><div class=\"telemetry-cell\">"
        "<small>FRIENDLY SHIPS</small><strong class=\"telemetry-value\">"
        "%02u / %02u</strong></div><div class=\"telemetry-cell\">"
        "<small>HOSTILE CONTACTS</small><strong class=\"telemetry-value\">"
        "%02u / %02u</strong></div></div></section>",
        game->computer_shots_fired,
        friendly_remaining,
        (unsigned int)SHIP_COUNT,
        hostile_remaining,
        (unsigned int)SHIP_COUNT
    ));

    if (game->phase == GAME_PHASE_FINISHED) {
        APPEND(append_mission_debrief(output, game, elapsed));
    }
    APPEND(append_document_end(output));
    return true;
}

bool render_interaction_script(StringBuffer *output)
{
    if (output == NULL) {
        return false;
    }

    APPEND(string_buffer_append(
        output,
        "(()=>{const difficultyInput=document.querySelector('#difficulty-select');"
        "const difficultyOutput=document.querySelector('[data-difficulty-name]');"
        "const difficultyNames=['Training Sim','Certified Grunt','Pilot','Predator',"
        "'Titan Protocol'];function updateDifficulty(){if(!difficultyInput)return;"
        "const level=Number(difficultyInput.value);"
        "difficultyInput.style.setProperty('--range-progress',`${(level-1)*25}%`);"
        "if(difficultyOutput)difficultyOutput.textContent=difficultyNames[level-1];"
        "document.querySelectorAll('[data-difficulty-step]').forEach(step=>{"
        "const active=Number(step.dataset.difficultyStep)===level;"
        "step.classList.toggle('active',active);"
        "step.setAttribute('aria-current',active?'step':'false')})}"
        "if(difficultyInput){document.documentElement.classList.add('js-enabled');"
        "difficultyInput.addEventListener('input',updateDifficulty);updateDifficulty()}"
        "document.querySelectorAll('[data-elapsed-timer]').forEach(timer=>{"
        "const initial=Number(timer.dataset.elapsedSeconds)||0;"
        "const loadedAt=Date.now();const updateTimer=()=>{"
        "const elapsed=initial+Math.floor((Date.now()-loadedAt)/1000);"
        "const minutes=String(Math.floor(elapsed/60)).padStart(2,'0');"
        "const seconds=String(elapsed%60).padStart(2,'0');"
        "timer.textContent=`${minutes}:${seconds}`};updateTimer();"
        "window.setInterval(updateTimer,1000)});"
        "const form=document.querySelector('#placement-form');"
        "const board=document.querySelector('[data-placement-board]');"
        "if(!form||!board)return;const shipSelect=form.elements.ship_id;"
        "const rowSelect=form.elements.row;const columnSelect=form.elements.column;"
        "const directionSelect=form.elements.direction;"
        "const directionNames=['NORTH','SOUTH','WEST','EAST'];"
        "const selectedShipName=document.querySelector('[data-selected-ship]');"
        "const selectedShipLength=document.querySelector('[data-selected-length]');"
        "const offsets=[[-1,0],[1,0],[0,-1],[0,1]];"
        "document.documentElement.classList.add('js-enabled');"
        "let selectedShip=shipSelect.value;let direction=Number(directionSelect.value);"
        "let origin={row:Number(rowSelect.value),column:Number(columnSelect.value)};"
        "function setShip(id){if(!id||![...shipSelect.options].some(o=>o.value===id))return;"
        "selectedShip=id;shipSelect.value=id;const option=shipSelect.selectedOptions[0];"
        "const card=document.querySelector(`[data-ship-card][data-ship-id=\"${id}\"]`);"
        "if(selectedShipName)selectedShipName.textContent=card?.dataset.shipName||"
        "option?.dataset.shipName||'';if(selectedShipLength)"
        "selectedShipLength.textContent=card?.dataset.shipLength||"
        "option?.dataset.shipLength||'0';"
        "document.querySelectorAll('[data-ship-card]').forEach(card=>{"
        "const active=card.dataset.shipId===id;card.setAttribute('aria-pressed',active);"
        "card.classList.toggle('selected',active)});updatePreview()}"
        "function setDirection(value){direction=value;directionSelect.value=String(value);"
        "document.querySelectorAll('[data-heading]').forEach(button=>"
        "button.setAttribute('aria-pressed',Number(button.dataset.heading)===value));"
        "const label=document.querySelector('[data-heading-label]');"
        "if(label)label.textContent=directionNames[value];updatePreview()}"
        "function updatePreview(cell){if(cell)origin={row:Number(cell.dataset.row),"
        "column:Number(cell.dataset.column)};rowSelect.value=String(origin.row);"
        "columnSelect.value=String(origin.column);"
        "document.querySelectorAll('.placement-cell').forEach(button=>"
        "button.classList.remove('preview-valid','preview-invalid'));"
        "if(!selectedShip)return;const card=document.querySelector("
        "`[data-ship-card][data-ship-id=\"${selectedShip}\"]`);"
        "const length=Number(card?.dataset.shipLength||0);let valid=length>0;"
        "const cells=[];for(let i=0;i<length;i++){const r=origin.row+offsets[direction][0]*i;"
        "const c=origin.column+offsets[direction][1]*i;"
        "const target=board.querySelector(`[data-row=\"${r}\"][data-column=\"${c}\"]`);"
        "if(!target||target.classList.contains('occupied'))valid=false;if(target)cells.push(target)}"
        "cells.forEach(target=>target.classList.add(valid?'preview-valid':'preview-invalid'))}"
        "function submitAt(cell){if(!selectedShip||!cell)return;updatePreview(cell);"
        "form.requestSubmit()}"
    ));
    APPEND(string_buffer_append(
        output,
        "document.querySelectorAll('[data-ship-card]').forEach(card=>{"
        "card.addEventListener('click',()=>setShip(card.dataset.shipId));"
        "card.addEventListener('dragstart',event=>{setShip(card.dataset.shipId);"
        "event.dataTransfer.setData('text/plain',card.dataset.shipId);"
        "event.dataTransfer.effectAllowed='move'})});"
        "board.addEventListener('pointerover',event=>{const cell=event.target.closest("
        "'.placement-cell');if(cell)updatePreview(cell)});"
        "board.addEventListener('focusin',event=>{const cell=event.target.closest("
        "'.placement-cell');if(cell)updatePreview(cell)});"
        "board.addEventListener('click',event=>{const cell=event.target.closest("
        "'.placement-cell');if(cell)submitAt(cell)});"
        "board.addEventListener('dragover',event=>{const cell=event.target.closest("
        "'.placement-cell');if(cell){event.preventDefault();event.dataTransfer.dropEffect='move';"
        "cell.classList.add('drop-target')}});"
        "board.addEventListener('dragleave',event=>{const cell=event.target.closest("
        "'.placement-cell');if(cell)cell.classList.remove('drop-target')});"
        "board.addEventListener('drop',event=>{const cell=event.target.closest("
        "'.placement-cell');if(!cell)return;event.preventDefault();"
        "board.querySelectorAll('.drop-target').forEach(node=>node.classList.remove('drop-target'));"
        "setShip(event.dataTransfer.getData('text/plain')||selectedShip);submitAt(cell)});"
        "document.querySelectorAll('[data-heading]').forEach(button=>"
        "button.addEventListener('click',()=>setDirection(Number(button.dataset.heading))));"
        "directionSelect.addEventListener('change',()=>setDirection(Number(directionSelect.value)));"
        "document.addEventListener('keydown',event=>{if(event.altKey||event.ctrlKey||"
        "event.metaKey||event.target.matches('input,select,textarea,[contenteditable=true]'))return;"
        "const key=event.key.toLowerCase();const headings={arrowup:0,w:0,arrowdown:1,s:1,"
        "arrowleft:2,a:2,arrowright:3,d:3};if(Object.prototype.hasOwnProperty.call(headings,key)){"
        "event.preventDefault();setDirection(headings[key])}});"
        "shipSelect.addEventListener('change',()=>setShip(shipSelect.value));"
        "rowSelect.addEventListener('change',()=>{origin.row=Number(rowSelect.value);updatePreview()});"
        "columnSelect.addEventListener('change',()=>{origin.column=Number(columnSelect.value);"
        "updatePreview()});setShip(selectedShip);setDirection(direction)})();"
    ));
    return true;
}

static bool append_titanfall_reference_styles(StringBuffer *output)
{
    APPEND(string_buffer_append(
        output,
        ":root{--tf-amber:#d6b36a;--tf-cyan:#7ecddd;"
        "--tf-panel:rgba(13,20,27,.94)}"
        "body{font-family:Arial,Helvetica,sans-serif}"
        ".board{font-family:Consolas,'Courier New',monospace}"
        ".hero h1,.page-heading h1{font-family:'Arial Narrow',"
        "'Roboto Condensed','Liberation Sans Narrow',Arial,sans-serif;"
        "font-stretch:condensed;font-weight:800;letter-spacing:.015em}"
        ".brand,.topbar-status,.eyebrow,.panel-heading,.hud small,"
        ".shot-legend,footer{font-family:Consolas,'Courier New',monospace}"
        ".topbar{background:linear-gradient(110deg,#0d151c,#151b21);"
        "border-bottom-color:rgba(126,205,221,.3)}"
        ".brand-mark{background:var(--tf-cyan);color:#091317;"
        "border:1px solid #a6e7ef;box-shadow:0 0 12px rgba(126,205,221,.18);"
        "clip-path:polygon(0 0,85% 0,100% 20%,100% 100%,0 100%)}"
        ".topbar-status{color:#aab8bf}.status-light{background:#89d4c7;"
        "box-shadow:0 0 8px rgba(137,212,199,.55)}"
        ".eyebrow{color:var(--tf-cyan)}"
        ".hero{border-left-color:var(--tf-amber);"
        "background:linear-gradient(90deg,rgba(22,34,41,.62),transparent 74%)}"
        ".hero em,.page-heading em,.panel-code,.selected-difficulty,"
        ".difficulty-index,.shot-counter strong,.outcome h2,.ship-card-id,"
        ".heading-controls legend span{color:var(--tf-amber)}"
        ".panel{background:linear-gradient(135deg,rgba(24,33,42,.97),"
        "rgba(13,19,25,.97));border-color:rgba(112,132,146,.42)}"
        ".panel:before{background:linear-gradient(90deg,var(--tf-amber),"
        "rgba(126,205,221,.55),transparent)}"
        ".panel-heading{border-bottom-color:rgba(143,164,177,.26);"
        "color:#d4d9dc;letter-spacing:.10em}"
        ".panel-heading span:first-child:before{content:'';display:inline-block;"
        "width:5px;height:5px;margin:0 8px 2px 0;background:var(--tf-cyan);"
        "clip-path:polygon(0 0,100% 0,70% 100%,0 100%)}"
        ".notice{border-left-color:var(--tf-amber);"
        "background:rgba(36,31,24,.92)}"
    ));
    APPEND(string_buffer_append(
        output,
        ".difficulty-index{background:rgba(214,179,106,.08);"
        "border-color:rgba(214,179,106,.58)}"
        ".difficulty-slider{background:linear-gradient(90deg,var(--tf-amber) "
        "var(--range-progress,0%),#303941 var(--range-progress,0%))}"
        ".difficulty-slider::-webkit-slider-thumb{background:var(--tf-amber);"
        "border-color:#f3e3bd;box-shadow:0 0 10px rgba(214,179,106,.3)}"
        ".difficulty-slider::-moz-range-thumb{background:var(--tf-amber);"
        "border-color:#f3e3bd;box-shadow:0 0 10px rgba(214,179,106,.3)}"
        ".difficulty-scale span:not(.active){color:#78858d}"
        ".difficulty-scale span.active{color:var(--tf-amber);"
        "border-color:var(--tf-amber);"
        "background:linear-gradient(90deg,rgba(214,179,106,.13),transparent);"
        "text-shadow:none}"
        ".action-button{background:var(--tf-amber);border:1px solid #e0c47e;"
        "color:#101419;font-family:'Arial Narrow','Roboto Condensed',Arial,sans-serif;"
        "font-weight:800;transition:background-color .15s,border-color .15s}"
        ".action-button:hover{background:#e5c27a;border-color:#f1d89f}"
        ".action-button:focus-visible,input:focus-visible,select:focus-visible,"
        ".fleet-ship-card:focus-visible,.heading-controls button:focus-visible{"
        "outline:1px solid var(--tf-cyan);outline-offset:2px}"
        ".hud{border-color:rgba(118,143,156,.55);"
        "background:rgba(94,117,129,.55)}"
        ".hud>div{background:var(--tf-panel)}"
        ".hud small{color:#9daab2;letter-spacing:.12em}"
        ".shell.spent{background:var(--tf-amber)}"
        ".fleet-ship-card.selected,.fleet-ship-card:focus-visible{"
        "border-color:var(--tf-amber);box-shadow:inset 3px 0 var(--tf-amber)}"
        ".heading-controls button[aria-pressed=true]{color:var(--tf-amber);"
        "border-color:var(--tf-amber);background:rgba(214,179,106,.08)}"
    ));
    return true;
}

static bool append_frontier_shell_styles(StringBuffer *output)
{
    APPEND(string_buffer_append(
        output,
        ":root{color-scheme:dark;--bg:#101419;--surface:#171e24;"
        "--panel:#202931;--grid:#26343d;--border:#3a454f;"
        "--text:#e8eaec;--secondary:#a3abb1;--muted:#6d7881;"
        "--orange:#e88b3a;--amber:#d4a15b;--friendly:#6e9fb9;"
        "--warning:#c65b48;--focus:#9dc7d7}*{box-sizing:border-box}"
        "html{min-height:100%;background:var(--bg);scroll-behavior:smooth}"
        "body{min-height:100vh;margin:0;color:var(--text);"
        "font-family:'Segoe UI',Arial,sans-serif;background-color:var(--bg);"
        "background-image:radial-gradient(ellipse at 82% 0%,"
        "rgba(163,171,177,.055),transparent 36%),"
        "linear-gradient(120deg,rgba(255,255,255,.012) 1px,transparent 1px),"
        "linear-gradient(rgba(255,255,255,.009) 1px,transparent 1px);"
        "background-size:auto,72px 72px,72px 72px}"
        "a{color:inherit}.topbar{min-height:72px;display:flex;"
        "align-items:center;justify-content:space-between;gap:18px;"
        "padding:10px clamp(16px,4vw,56px);background:#12181d;"
        "border-bottom:1px solid #354149;box-shadow:0 4px 16px #080b0e55}"
        ".brand{display:flex;align-items:center;gap:12px;color:var(--text);"
        "text-decoration:none}.brand-mark{display:grid;place-items:center;"
        "width:40px;height:38px;background:var(--orange);color:#11171b;"
        "font:800 15px 'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;"
        "clip-path:polygon(0 0,82% 0,100% 20%,100% 100%,0 100%)}"
        ".brand-copy strong,.brand-copy small{display:block}"
        ".brand-copy strong{font:800 14px 'Bahnschrift','Arial Narrow',"
        "'Segoe UI',sans-serif;letter-spacing:.11em}"
        ".brand-copy small{margin-top:4px;color:var(--muted);"
        "font:10px Consolas,'Courier New',monospace;letter-spacing:.12em}"
        ".topbar-status{display:flex;align-items:center;gap:9px;"
        "color:var(--secondary);font:10px Consolas,'Courier New',monospace;"
        "letter-spacing:.08em}.topbar-status b{padding:5px 8px;"
        "color:var(--friendly);border:1px solid #496675;font-weight:600}"
        ".status-light{display:inline-block;width:7px;height:7px;"
        "background:var(--friendly);transform:rotate(45deg)}"
        ".page-shell{width:min(1480px,94vw);margin:clamp(22px,3.4vw,46px) auto 56px}"
        ".page-heading{position:relative;margin:0 0 22px;padding:2px 0 2px 17px;"
        "border-left:3px solid var(--orange);"
        "background:linear-gradient(90deg,#20293166,transparent 74%)}"
        ".page-heading .eyebrow,.eyebrow{margin:0;color:var(--friendly);"
        "font:600 10px Consolas,'Courier New',monospace;letter-spacing:.14em}"
        ".page-heading h1{margin:8px 0 7px;font:800 clamp(28px,4.2vw,46px)/1.02 "
        "'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;"
        "font-stretch:condensed;letter-spacing:.015em;text-transform:uppercase}"
        ".page-heading h1 em{color:var(--orange);font-style:normal}"
        ".page-heading>p:last-child{max-width:760px;margin:0;color:var(--secondary);"
        "font-size:14px;line-height:1.55}"
        "footer{display:flex;justify-content:space-between;gap:16px;"
        "padding:16px clamp(16px,4vw,56px);border-top:1px solid #303a41;"
        "color:var(--muted);font:9px Consolas,'Courier New',monospace;"
        "letter-spacing:.12em}"
    ));
    return true;
}

static bool append_frontier_panel_styles(StringBuffer *output)
{
    APPEND(string_buffer_append(
        output,
        ".panel{position:relative;min-width:0;margin:0;padding:18px;"
        "background:linear-gradient(145deg,#202931,#171e24 72%);"
        "border:1px solid #3a454f;clip-path:polygon(0 9px,9px 0,"
        "calc(100% - 14px) 0,100% 14px,100% 100%,0 100%)}"
        ".panel:before{content:'';position:absolute;top:0;left:0;width:58px;"
        "height:2px;background:linear-gradient(90deg,var(--orange),transparent)}"
        ".panel-heading{display:flex;align-items:center;gap:12px;"
        "min-height:42px;padding:0 0 12px;margin:0 0 14px;"
        "border-bottom:1px solid #39444b;color:var(--text);"
        "font:600 10px Consolas,'Courier New',monospace;letter-spacing:.11em}"
        ".section-heading h2,.board-heading h2{margin:0;"
        "font:700 16px 'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;"
        "letter-spacing:.025em;text-transform:uppercase}"
        ".section-heading p{margin:4px 0 0;color:var(--muted);"
        "font:10px Consolas,'Courier New',monospace;letter-spacing:.04em}"
        ".section-index{display:grid;place-items:center;flex:0 0 30px;height:30px;"
        "border:1px solid #58636a;color:var(--orange);font-size:11px}"
        ".panel-code{margin-left:auto;color:var(--amber);font-size:9px;"
        "white-space:nowrap}.notice{display:flex;align-items:flex-start;gap:10px;"
        "margin:0 0 15px;padding:11px 13px;background:#28231d;"
        "border:1px solid #594735;border-left:3px solid var(--amber);"
        "color:#e8d7bd;font-size:13px;line-height:1.45}"
        ".notice-mark{display:grid;place-items:center;flex:0 0 18px;height:18px;"
        "border:1px solid var(--amber);color:var(--amber);font:700 11px "
        "Consolas,'Courier New',monospace}"
    ));
    APPEND(string_buffer_append(
        output,
        ".notice>span:last-child{min-width:0}"
        ".terminal-status{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));"
        "margin:0 0 20px;border-top:1px solid #344049;border-bottom:1px solid #344049;"
        "background:#141a1f99}.terminal-status>div{padding:10px 14px;"
        "border-right:1px solid #303a41}.terminal-status>div:last-child{border:0}"
        ".terminal-status small,.terminal-status strong{display:block}"
        ".terminal-status small,.telemetry-cell small,.debrief-stat small{"
        "color:var(--muted);font:9px Consolas,'Courier New',monospace;"
        "letter-spacing:.11em}.terminal-status strong{margin-top:5px;"
        "font:600 11px Consolas,'Courier New',monospace;letter-spacing:.04em}"
        ".terminal-status .status-light{margin-right:7px}"
        ".config-panel{max-width:1120px;margin:0 auto;padding:clamp(16px,3vw,30px)}"
        ".config-form{display:grid;gap:22px;max-width:none}"
        ".config-grid{display:grid;grid-template-columns:minmax(220px,.72fr) "
        "minmax(0,1.28fr);gap:clamp(20px,4vw,48px);align-items:start}"
        ".config-field,.difficulty-field{min-width:0}"
    ));
    APPEND(string_buffer_append(
        output,
        ".difficulty-field{margin:0;padding:0;border:0}"
        ".field-label{display:block;margin:0 0 9px;color:var(--secondary);"
        "font:600 10px Consolas,'Courier New',monospace;letter-spacing:.12em}"
        ".input-with-unit{display:flex;align-items:stretch;"
        "border:1px solid #45535d;background:#11171c}"
        ".input-with-unit input,input,select{min-width:0;color:var(--text);"
        "background:#11171c;border:1px solid #45535d;border-radius:0;"
        "padding:11px 12px;font:14px 'Segoe UI',Arial,sans-serif}"
        ".input-with-unit input{flex:1;border:0}"
        ".input-unit{display:grid;place-items:center;padding:0 12px;"
        "border-left:1px solid #354149;color:var(--muted);"
        "font:10px Consolas,'Courier New',monospace}"
        "input:focus-visible,select:focus-visible,button:focus-visible{"
        "outline:2px solid var(--focus);outline-offset:2px}"
        ".field-help{margin:8px 0 0;color:var(--muted);font-size:11px;line-height:1.5}"
        ".field-help strong{color:var(--amber);font-family:Consolas,monospace}"
        ".difficulty-readout{display:flex;align-items:baseline;gap:11px;margin:0 0 13px}"
        ".difficulty-index{color:var(--orange);font:700 14px Consolas,monospace}"
        ".selected-difficulty{color:var(--text);font:700 19px "
        "'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;"
        "letter-spacing:.035em;text-transform:uppercase}"
        ".difficulty-slider{display:block;width:100%;height:7px;margin:0;"
        "appearance:none;border:0;padding:0;cursor:pointer;"
        "background:linear-gradient(90deg,var(--orange) "
        "var(--range-progress,0%),#3b454b var(--range-progress,0%))}"
        ".difficulty-slider::-webkit-slider-thumb{appearance:none;width:17px;height:17px;"
        "border:2px solid #f0c17f;background:#202931;transform:rotate(45deg)}"
        ".difficulty-slider::-moz-range-thumb{width:13px;height:13px;"
        "border:2px solid #f0c17f;background:#202931;transform:rotate(45deg)}"
        ".difficulty-scale{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));"
        "gap:5px;margin-top:12px}.difficulty-scale span{min-height:34px;"
        "padding:7px 5px;border-left:2px solid #414b52;color:#77828a;"
        "font:8px/1.3 Consolas,'Courier New',monospace;letter-spacing:.025em}"
        ".difficulty-scale span.active{border-color:var(--orange);"
        "background:#e88b3a12;color:#f0c17f}"
        ".config-footer{display:flex;align-items:center;justify-content:space-between;"
        "gap:16px;padding-top:16px;border-top:1px solid #354149}"
        ".deployment-sequence{display:flex;flex-wrap:wrap;gap:14px;margin:0;"
        "color:var(--muted);font:9px Consolas,'Courier New',monospace;"
        "letter-spacing:.07em}.deployment-sequence span:first-child{color:var(--amber)}"
        ".action-button{display:inline-flex;align-items:center;justify-content:space-between;"
        "gap:18px;min-height:44px;padding:0 16px;background:var(--orange);"
        "border:1px solid #f1ad6b;color:#171a1c;border-radius:0;cursor:pointer;"
        "font:700 11px 'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;"
        "letter-spacing:.09em;text-transform:uppercase;"
        "clip-path:polygon(0 0,calc(100% - 12px) 0,100% 12px,100% 100%,0 100%);"
        "transition:background-color .15s ease,border-color .15s ease}"
        ".action-button:hover{background:#f0a553;border-color:#ffd09a}"
        ".action-button span{font-size:16px}"
    ));
    return true;
}

static bool append_frontier_map_styles(StringBuffer *output)
{
    APPEND(string_buffer_append(
        output,
        ".boards{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));"
        "gap:16px;align-items:start}.board-panel{min-width:0;padding:16px 14px}"
        ".board-heading{justify-content:space-between;align-items:center}"
        ".board-heading>div{display:grid;gap:5px}.side-designation{"
        "display:inline-block;width:max-content;padding:4px 7px;"
        "font:700 8px Consolas,'Courier New',monospace;letter-spacing:.11em}"
        ".friendly-designation{border-left:2px solid var(--friendly);"
        "background:#6e9fb914;color:#9bc4d5}"
        ".hostile-designation{border-left:2px solid var(--orange);"
        "background:#e88b3a12;color:#e8b477}"
        ".board-index{color:var(--muted);font:9px Consolas,'Courier New',monospace;"
        "white-space:nowrap}.board-wrap{max-width:100%;overflow-x:auto;padding:2px}"
        ".board{border-collapse:collapse;table-layout:fixed;margin:0 auto;"
        "font:12px Consolas,'Courier New',monospace}"
        ".board th{width:31px;height:27px;padding:0;color:#9ba5ab;"
        "font:10px Consolas,'Courier New',monospace;text-align:center}"
        ".board th:first-child{width:32px;color:#718089}"
        ".board td,.board-panel .board td,.board.placement-board td{"
        "width:clamp(26px,3.05vw,38px);height:clamp(26px,3.05vw,38px);"
        "padding:0;border:1px solid #3b4850;background:#1a2228;text-align:center}"
        ".board td span{display:grid;place-items:center;height:100%;line-height:1}"
        ".board td.water{color:#5d6b73;background:#1a2228}"
        ".board td.friendly-ship{background-color:#263944!important;"
        "background-image:repeating-linear-gradient(135deg,#6e9fb91c 0 2px,"
        "transparent 2px 7px)!important;color:#c5d6df;font-weight:700}"
        ".ship-marker{font-size:11px}"
        ".board td.shot-hit{background-color:#472a25;border-color:#965346;"
        "color:#f0a17e}.board td.shot-miss{background-color:#202f37;"
        "border-color:#4b6877;color:#9fc3d1}"
        ".board td.sunk-contact{background-image:repeating-linear-gradient("
        "135deg,#c65b4833 0 3px,transparent 3px 7px);"
        "border-color:var(--warning);color:#ffd2c3}"
        ".shot-marker{font:800 14px Consolas,'Courier New',monospace}"
        ".hostile-board .shot-marker{font-size:14px}"
        ".target{padding:0!important}.target form{width:100%;height:100%;margin:0}"
        ".target button{display:grid;place-items:center;width:100%;height:100%;"
        "padding:0;border:0;background:#6e9fb90a;color:#71828c;cursor:pointer;"
        "font:13px Consolas,'Courier New',monospace}"
        ".target button:hover,.target button:focus-visible{"
        "background:#e88b3a;color:#11171b;outline:2px solid #f3ba78;"
        "outline-offset:-3px}"
        ".placement-cell{display:grid;place-items:center;width:100%;height:100%;"
        "padding:0;border:0;background:transparent;color:#60727c;"
        "font:12px Consolas,'Courier New',monospace;cursor:pointer}"
        ".placement-cell:hover,.placement-cell:focus-visible{"
        "background:#6e9fb926;color:#d9e8ef;outline:2px solid var(--friendly);"
        "outline-offset:-3px}.placement-cell.occupied{color:#e3b176;font-weight:800}"
        ".placement-cell.preview-valid{background:#6e9fb947;color:#e8f4fa;"
        "box-shadow:inset 0 0 0 2px var(--friendly)}"
        ".placement-cell.preview-invalid{background:#c65b483d;color:#ffe2d9;"
        "box-shadow:inset 0 0 0 2px var(--warning)}"
        ".placement-cell.drop-target{outline:2px solid var(--orange);"
        "outline-offset:-3px}.shot-legend{display:flex;flex-wrap:wrap;gap:12px;"
        "margin:-2px 0 10px;color:var(--secondary);font:8px Consolas,monospace;"
        "letter-spacing:.045em}.shot-legend span{display:inline-flex;"
        "align-items:center;gap:5px}.shot-legend i{font-style:normal;font-weight:800}"
        ".legend-hit{color:#e8a173}.legend-miss{color:#8fb9ca}"
        ".legend-sunk{color:var(--warning)}"
        ".board-caption,.map-readout{display:flex;justify-content:space-between;"
        "gap:10px;margin-top:10px;padding-top:8px;border-top:1px solid #344049;"
        "color:var(--muted);font:8px Consolas,'Courier New',monospace;"
        "letter-spacing:.07em}.map-readout strong{color:var(--friendly);font-size:11px}"
    ));
    return true;
}

static bool append_frontier_manifest_styles(StringBuffer *output)
{
    APPEND(string_buffer_append(
        output,
        ".placement-layout{display:grid;grid-template-columns:"
        "minmax(0,1.18fr) minmax(340px,.82fr);gap:16px;align-items:start}"
        ".manifest-columns,.fleet-row{display:grid;"
        "grid-template-columns:30px minmax(0,1fr) 78px 76px;"
        "align-items:center;gap:8px}"
        ".manifest-columns{padding:0 9px 7px;color:var(--muted);"
        "font:8px Consolas,'Courier New',monospace;letter-spacing:.08em}"
        ".fleet-rows{border-top:1px solid #354149}"
        ".fleet-row{width:100%;min-height:48px;padding:7px 9px;"
        "border:0;border-bottom:1px solid #354149;background:transparent;"
        "text-align:left;color:var(--text);font:inherit}"
        ".fleet-ship-card{position:relative;cursor:pointer}"
        ".fleet-ship-card:hover{background:#ffffff08}"
        ".fleet-ship-card[aria-pressed=true]{"
        "background:#e88b3a12;box-shadow:inset 3px 0 var(--orange)}"
        ".fleet-row.deployed{color:#8c989e}"
        ".ship-card-id{color:var(--amber);font:700 12px Consolas,monospace}"
        ".ship-card-name{font:600 11px 'Segoe UI',Arial,sans-serif;"
        "text-transform:uppercase}.ship-card-length,.ship-card-status{"
        "color:var(--muted);font:8px Consolas,'Courier New',monospace;"
        "white-space:nowrap}.ship-card-status{color:var(--friendly)}"
        ".deployed .ship-card-status{color:#829198}"
        ".selected-vessel{display:grid;grid-template-columns:1fr auto;"
        "gap:4px 12px;margin:12px 0;padding:10px 12px;"
        "border-left:2px solid var(--orange);background:#141a1f}"
        ".selected-vessel .eyebrow{grid-column:1/-1;font-size:8px}"
        ".selected-vessel strong{font:700 14px "
        "'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;text-transform:uppercase}"
        ".selected-vessel>span:last-child{align-self:center;color:var(--muted);"
        "font:8px Consolas,'Courier New',monospace}"
        ".selected-vessel output{color:var(--amber)}"
        ".placement-form{display:grid;gap:11px;max-width:none}"
        ".placement-fields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));"
        "gap:9px}.field-control{display:grid;gap:6px;color:var(--secondary);"
        "font:9px Consolas,'Courier New',monospace;letter-spacing:.08em}"
        ".field-control select{width:100%;padding:8px 9px;font-size:12px}"
        ".placement-fields .ship-select{grid-column:1/-1}"
        ".heading-controls{display:none;margin:0;padding:8px;border:1px solid #3a454f;"
        "grid-template-columns:repeat(3,34px);grid-template-rows:repeat(3,30px);"
        "gap:3px;width:max-content}.js-enabled .direction-select{display:none}"
        ".js-enabled .heading-controls{display:grid}"
        ".heading-controls legend{padding:0 5px;color:var(--muted);"
        "font:9px Consolas,'Courier New',monospace;letter-spacing:.08em}"
        ".heading-controls legend span{color:var(--amber)}"
        ".heading-controls button{width:34px;height:30px;padding:0;"
        "border:1px solid #46525a;background:#171e24;color:var(--text);"
        "cursor:pointer;font:16px Consolas,monospace}"
        ".heading-controls button:nth-of-type(1){grid-column:2;grid-row:1}"
        ".heading-controls button:nth-of-type(2){grid-column:1;grid-row:2}"
        ".heading-controls button:nth-of-type(3){grid-column:3;grid-row:2}"
        ".heading-controls button:nth-of-type(4){grid-column:2;grid-row:3}"
        ".heading-controls button[aria-pressed=true]{"
        "border-color:var(--orange);color:var(--orange)}"
        ".placement-hint{margin:0;color:var(--muted);"
        "font:8px Consolas,'Courier New',monospace;letter-spacing:.08em}"
        ".placement-form>.action-button{justify-self:start}"
    ));
    return true;
}

static bool append_frontier_combat_styles(StringBuffer *output)
{
    APPEND(string_buffer_append(
        output,
        ".operation-bar{display:grid;grid-template-columns:minmax(180px,1.4fr)"
        "repeat(4,minmax(100px,1fr));align-items:stretch;margin:0 0 16px;"
        "border-top:1px solid #45515a;border-bottom:1px solid #45515a;"
        "background:#171e24d9}.operation-bar>div{display:flex;flex-direction:column;"
        "justify-content:center;gap:5px;min-width:0;padding:9px 13px;"
        "border-left:1px solid #354149}.operation-bar>div:first-child{border:0}"
        ".operation-bar small{color:var(--muted);font:8px Consolas,monospace;"
        "letter-spacing:.1em}.operation-bar strong{overflow:hidden;color:var(--text);"
        "font:600 11px Consolas,'Courier New',monospace;text-overflow:ellipsis;"
        "white-space:nowrap}.operation-identity{flex-direction:row!important;"
        "align-items:center;justify-content:flex-start!important;gap:11px!important}"
        ".operation-identity>div{display:grid;gap:5px}"
        ".operation-marker{width:21px;height:21px;border:1px solid var(--orange);"
        "background:linear-gradient(135deg,#e88b3a22 0 45%,transparent 45% 55%,"
        "#e88b3a22 55%);transform:rotate(45deg)}"
        ".operation-state.state-active{color:#a7c7d4}"
        ".operation-state.state-closed{color:var(--amber)}"
        ".telemetry-strip{margin-top:16px;padding:14px 16px;"
        "border-top:1px solid #46515a;border-bottom:1px solid #46515a;"
        "background:linear-gradient(90deg,#202931,#171e24)}"
        ".telemetry-header{display:flex;align-items:center;justify-content:space-between;"
        "gap:12px;margin-bottom:12px}.telemetry-header h2{margin:4px 0 0;"
        "font:700 14px 'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;"
        "letter-spacing:.04em;text-transform:uppercase}"
        ".telemetry-link{display:flex;align-items:center;gap:7px;color:var(--friendly);"
        "font:8px Consolas,'Courier New',monospace;letter-spacing:.08em}"
        ".telemetry-link i{width:6px;height:6px;background:var(--friendly);"
        "transform:rotate(45deg)}"
        ".telemetry-grid{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));"
        "border-top:1px solid #3a454f;border-bottom:1px solid #3a454f}"
        ".telemetry-cell{display:flex;flex-direction:column;justify-content:center;"
        "min-height:70px;padding:9px 12px;border-right:1px solid #3a454f}"
        ".telemetry-cell:last-child{border-right:0}"
        ".telemetry-cell small{margin-bottom:7px;white-space:nowrap}"
        ".telemetry-value{color:var(--text);font:700 18px Consolas,"
        "'Courier New',monospace;font-variant-numeric:tabular-nums}"
        ".rounds{display:flex;gap:3px;margin-top:7px}"
        ".round{display:block;width:5px;height:10px;background:#45515a;"
        "clip-path:polygon(20% 0,80% 0,100% 100%,0 100%)}"
        ".round.spent{background:var(--orange)}"
        ".mission-debrief{margin-top:18px;padding:18px 20px;"
        "background:#1b2228;border:1px solid #4a555d;"
        "clip-path:polygon(0 10px,10px 0,calc(100% - 16px) 0,100% 16px,100% 100%,0 100%)}"
        ".mission-debrief.result-victory{border-top:3px solid var(--friendly)}"
        ".mission-debrief.result-defeat{border-top:3px solid var(--warning)}"
        ".debrief-heading{display:flex;align-items:center;justify-content:space-between;"
        "gap:14px;padding-bottom:13px;border-bottom:1px solid #3a454f}"
        ".debrief-heading h2{margin:5px 0 0;font:800 21px "
        "'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;text-transform:uppercase}"
        ".result-stamp{padding:8px 10px;border:1px solid currentColor;"
        "font:700 10px Consolas,'Courier New',monospace;letter-spacing:.08em}"
        ".result-victory .result-stamp{color:var(--friendly)}"
        ".result-defeat .result-stamp{color:#df8b79}"
        ".debrief-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));"
        "margin:13px 0 16px;border-top:1px solid #343f46;border-left:1px solid #343f46}"
        ".debrief-stat{display:flex;flex-direction:column;gap:7px;min-height:66px;"
        "padding:10px;border-right:1px solid #343f46;border-bottom:1px solid #343f46}"
        ".debrief-label{color:var(--amber);font:600 12px "
        "'Bahnschrift','Arial Narrow','Segoe UI',sans-serif;text-transform:uppercase}"
    ));
    return true;
}

static bool append_frontier_responsive_styles(StringBuffer *output)
{
    return string_buffer_append(
        output,
        "@media(max-width:1050px){.placement-layout{"
        "grid-template-columns:minmax(0,1fr) minmax(315px,.9fr)}"
        ".operation-bar{grid-template-columns:repeat(4,minmax(0,1fr))}"
        ".operation-identity{grid-column:span 2}}"
        "@media(max-width:860px){.boards{grid-template-columns:1fr}"
        ".board-panel{padding:15px}.board td,.board-panel .board td,"
        ".board.placement-board td{width:clamp(28px,6vw,36px);"
        "height:clamp(28px,6vw,36px)}"
        ".board td span{min-height:28px}.placement-layout{grid-template-columns:1fr}"
        ".manifest-panel{order:2}.terminal-status{grid-template-columns:repeat(2,1fr)}"
        ".terminal-status>div:nth-child(2){border-right:0}"
        ".terminal-status>div:nth-child(-n+2){border-bottom:1px solid #303a41}"
        ".telemetry-grid{grid-template-columns:repeat(3,minmax(0,1fr))}"
        ".telemetry-cell:nth-child(3){border-right:0}"
        ".telemetry-cell:nth-child(-n+3){border-bottom:1px solid #3a454f}}"
        "@media(max-width:600px){.topbar{min-height:62px;padding:8px 12px}"
        ".brand-mark{width:34px;height:33px}.brand-copy strong{font-size:12px}"
        ".brand-copy small{font-size:8px}.topbar-status{gap:6px;font-size:8px}"
        ".topbar-status b{padding:4px 5px}.page-shell{width:calc(100% - 24px);"
        "margin:20px auto 36px}.page-heading{margin-bottom:16px}"
        ".page-heading h1{font-size:clamp(25px,8vw,36px)}"
        ".terminal-status>div{padding:8px}.terminal-status small{font-size:8px}"
        ".terminal-status strong{font-size:9px}.panel{padding:13px 10px}"
        ".config-grid{grid-template-columns:1fr;gap:20px}"
        ".difficulty-scale{grid-template-columns:repeat(2,minmax(0,1fr))}"
        ".config-footer{align-items:flex-start;flex-direction:column}"
        ".action-button{min-height:46px}.operation-bar{grid-template-columns:repeat(2,1fr)}"
        ".operation-bar>div:nth-child(odd){border-left:0}"
        ".operation-bar>div:nth-child(-n+3){border-bottom:1px solid #354149}"
        ".operation-identity{grid-column:auto}.board-panel{padding:12px 8px}"
        ".board th,.board th:first-child{width:27px;font-size:9px}"
        ".board td,.board-panel .board td,.board.placement-board td{"
        "width:clamp(25px,7vw,31px);height:clamp(25px,7vw,31px)}"
        ".board td span{min-height:25px}.shot-legend{gap:8px;font-size:7px}"
        ".board-caption{font-size:7px}.telemetry-strip{padding:12px 10px}"
        ".telemetry-grid{grid-template-columns:repeat(2,minmax(0,1fr))}"
        ".telemetry-cell:nth-child(3){border-right:1px solid #3a454f}"
        ".telemetry-cell:nth-child(even){border-right:0}"
        ".telemetry-cell:nth-child(-n+4){border-bottom:1px solid #3a454f}"
        ".debrief-heading{align-items:flex-start;flex-direction:column}"
        ".debrief-grid{grid-template-columns:repeat(2,minmax(0,1fr))}"
        ".manifest-columns,.fleet-row{grid-template-columns:24px minmax(0,1fr) 58px 60px}"
        ".manifest-columns{font-size:7px}.fleet-row{padding:7px 5px}"
        ".ship-card-name{font-size:10px}footer{flex-direction:column;gap:6px}}"
        "@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}*,"
        "*:before,*:after{scroll-behavior:auto!important;transition:none!important;"
        "animation:none!important}}"
    );
}

bool render_stylesheet(StringBuffer *output)
{
    if (output == NULL) {
        return false;
    }
    if (!string_buffer_append(
        output,
        ":root{color-scheme:dark;--bg:#0B0E11;--panel:#151B21;"
        "--grid:#222B33;--border:#3A454F;--orange:#F36B21;"
        "--text:#E8EAED;--muted:#909AA4}*{box-sizing:border-box}"
        "body{margin:0;background:var(--bg);color:var(--text);font-family:"
        "Consolas,'Courier New',monospace;background-image:linear-gradient("
        "rgba(255,255,255,.018) 1px,transparent 1px);background-size:100% 4px}"
        ".topbar{height:74px;border-bottom:1px solid var(--border);display:"
        "flex;justify-content:space-between;align-items:center;padding:0 5vw;"
        "background:#10151a}.brand{display:flex;gap:12px;align-items:center;"
        "color:var(--text);text-decoration:none;font-weight:bold;letter-spacing:"
        ".12em}.brand small{display:block;color:var(--muted);font-size:9px;"
        "margin-top:5px}.brand-mark{background:var(--orange);color:#111;padding:"
        "9px;font-weight:900}.topbar-status,.eyebrow,.panel-heading,footer{"
        "font-size:11px;letter-spacing:.14em;color:var(--muted)}.status-light{"
        "display:inline-block;width:7px;height:7px;border-radius:50%;"
        "background:#80c98b;margin:0 5px}.page-shell{width:min(1440px,94vw);"
        "margin:40px auto}.hero{padding:42px 3vw 30px;border-left:3px solid "
        "var(--orange);margin-bottom:28px}.hero h1,.page-heading h1{font-size:"
        "clamp(28px,5vw,56px);margin:14px 0;letter-spacing:.04em}.hero em,"
        ".page-heading em{font-style:normal;color:var(--orange)}.lede,.page-heading"
        " p:last-child{color:var(--muted);max-width:740px;line-height:1.6}"
        ".panel{background:var(--panel);border:1px solid var(--border);"
        "padding:20px;margin:18px 0;position:relative}.panel:before{content:'';"
        "position:absolute;top:-1px;left:-1px;width:32px;height:3px;"
        "background:var(--orange)}.panel-heading{display:flex;justify-content:"
        "space-between;gap:12px;border-bottom:1px solid var(--border);"
        "padding-bottom:14px;margin-bottom:18px}.panel-code{color:var(--orange)}"
        ".config-form,.placement-form{display:grid;gap:18px;max-width:700px}"
        "label{display:grid;gap:8px;color:var(--text);font-size:13px}"
        "input,select{background:#0d1216;color:var(--text);border:1px solid "
        "var(--border);padding:11px;font:inherit;min-width:0}input[type=range]{"
        "accent-color:var(--orange);padding:0}.field-help{color:var(--muted);"
        "font-size:12px;margin:-12px 0 0}.difficulty-readout{display:flex;"
        "align-items:center;gap:10px}.difficulty-index{display:inline-grid;"
        "place-items:center;min-width:34px;height:30px;background:#282016;"
        "border:1px solid #684329;color:var(--orange);font-size:13px;"
        "font-weight:bold;letter-spacing:.1em}.selected-difficulty{color:"
        "var(--orange);font-size:16px;letter-spacing:.08em;text-transform:uppercase}"
        "input[type=range].difficulty-slider{appearance:none;height:8px;"
        "border:0;padding:0;background:linear-gradient(90deg,var(--orange) "
        "var(--range-progress,0%),#303941 var(--range-progress,0%));cursor:pointer}"
        ".difficulty-slider::-webkit-slider-thumb{appearance:none;width:18px;"
        "height:18px;background:var(--orange);border:2px solid #ffe0c9;"
        "transform:rotate(45deg);box-shadow:0 0 12px #f36b2180}"
        ".difficulty-slider::-moz-range-thumb{width:14px;height:14px;"
        "background:var(--orange);border:2px solid #ffe0c9;transform:rotate(45deg);"
        "box-shadow:0 0 12px #f36b2180}.difficulty-scale{display:grid;"
        "grid-template-columns:repeat(5,1fr);gap:8px;color:var(--muted);"
        "font-size:9px}.difficulty-scale span{padding:7px 4px;border-left:2px solid "
        "var(--border);transition:color .15s,border-color .15s,background .15s}"
        ".difficulty-scale span.active{color:var(--orange);border-color:var(--orange);"
        "background:linear-gradient(90deg,#f36b2118,transparent);"
        "text-shadow:0 0 10px #f36b2150}.action-button{background:"
        "var(--orange);color:#111;border:0;padding:14px 18px;font-family:inherit;"
        "font-weight:700;font-size:12px;letter-spacing:.08em;text-align:left;"
        "cursor:pointer;width:"
        "fit-content}.action-button span{font-size:18px;margin-left:18px}"
        ".action-button:hover{background:#ff8749}.notice{border-left:3px solid "
        "var(--orange);background:#211b17;padding:13px 16px;line-height:1.5}"
        ".page-heading{margin:30px 0}.page-heading h1{font-size:clamp(25px,4vw,42px)}"
    )) {
        return false;
    }

    if (!string_buffer_append(
        output,
        ".board-wrap{overflow-x:auto}.board{border-collapse:collapse;table-layout:"
        "fixed;margin:0 auto}.board th{width:34px;height:27px;color:var(--muted);"
        "font-size:10px;font-weight:normal}.board td{width:34px;height:34px;"
        "border:1px solid var(--border);background:var(--grid);text-align:center;"
        "padding:0}.board td span{display:block;line-height:32px}.friendly-ship{"
        "background:#3a3128!important;color:var(--orange);font-weight:bold}"
        ".water{color:#53606b}.hit{background:#51271c!important;color:#ff7944;"
        "font-size:21px}.miss{color:#9ba8b1}.target{padding:0!important}"
        ".target form{height:100%}.target button{width:100%;height:100%;border:0;"
        "background:transparent;color:#65717b;cursor:pointer;font:inherit}"
        ".target button:hover,.target button:focus{background:var(--orange);"
        "color:#111;outline:0}.fleet-list ul{display:flex;flex-wrap:wrap;gap:18px;"
        "padding-left:20px;color:var(--muted)}.placement-form{grid-template-columns:"
        "repeat(2,minmax(130px,1fr));align-items:end}.placement-form label:first-child,"
        ".placement-form .action-button{grid-column:1/-1}.hud{display:grid;"
        "grid-template-columns:repeat(auto-fit,minmax(120px,1fr));gap:1px;"
        "background:var(--border);border:1px solid var(--border);margin:20px 0}"
        ".hud>div{background:var(--panel);padding:12px;min-height:66px}.hud small,"
        ".hud strong{display:block}.hud small{color:var(--muted);font-size:9px;"
        "letter-spacing:.1em;margin-bottom:7px}.hud strong{font-size:13px}"
        ".shot-counter strong{font-size:22px;color:var(--orange)}.shells{display:"
        "flex;gap:3px;margin-top:8px}.shell{height:10px;width:4px;background:"
        "var(--border);display:inline-block;border-radius:2px 2px 0 0}.shell.spent{"
        "background:var(--orange)}.boards{display:grid;grid-template-columns:"
        "repeat(2,minmax(0,1fr));gap:18px}.board-panel{min-width:0;padding:14px 8px}"
        ".board-panel .board th{width:clamp(22px,2.4vw,34px)}.board-panel .board td{"
        "width:clamp(22px,2.4vw,34px);height:clamp(22px,2.4vw,34px)}"
        ".board-panel .board td span,.target button{line-height:clamp(20px,2.4vw,32px)}"
        ".outcome{text-align:center}.outcome h2{color:var(--orange)}footer{"
        "text-align:center;padding:30px;border-top:1px solid #222b33}"
        "@media(max-width:850px){.boards{grid-template-columns:1fr}.difficulty-scale{"
        "grid-template-columns:repeat(2,1fr)}.topbar-status{font-size:9px}}"
        "@media(max-width:520px){.page-shell{width:96vw;margin:22px auto}.panel{padding:"
        "14px 8px}.topbar{padding:0 3vw}.placement-form{grid-template-columns:1fr}"
        ".placement-form label,.placement-form .action-button{grid-column:1}"
        ".board th{width:27px}.board td{width:27px;height:28px}}"
    )) {
        return false;
    }

    if (!string_buffer_append(
        output,
        ".page-shell{margin:18px auto}.page-heading{margin:14px 0}.page-heading p:last-child{"
        "margin:8px 0}.panel{padding:14px;margin:12px 0}.panel-heading{padding-bottom:9px;"
        "margin-bottom:10px}.boards{gap:10px}.board-panel{padding:10px 6px}"
        ".placement-layout{display:grid;grid-template-columns:minmax(360px,1.05fr) "
        "minmax(330px,.95fr);align-items:start;gap:10px}.placement-layout>.panel{margin:0}"
        ".hud{margin:12px 0}.hud>div{padding:9px;min-height:56px}"
        ".placement-board td{width:clamp(25px,3vw,34px);height:clamp(25px,3vw,34px)}"
        ".placement-cell{display:block;width:100%;height:100%;padding:0;border:0;"
        "background:transparent;color:#56636d;font:inherit;cursor:pointer}"
        ".placement-cell:hover,.placement-cell:focus-visible{background:#34414b;"
        "color:var(--text);outline:1px solid var(--orange);outline-offset:-2px}"
        ".placement-cell.occupied{color:var(--orange);font-weight:bold}"
        ".placement-cell.preview-valid{background:#32513d;color:#d9ffe4;"
        "box-shadow:inset 0 0 0 2px #65bd78}"
        ".placement-cell.preview-invalid{background:#5b2a1e;color:#ffe1d8;"
        "box-shadow:inset 0 0 0 2px #ff7044}"
        ".placement-cell.drop-target{outline:2px solid var(--orange);outline-offset:-3px}"
        ".fleet-list h2{font-size:13px;margin:0 0 9px}.fleet-cards{display:flex;"
        "flex-wrap:wrap;gap:7px}.fleet-ship-card{display:grid;grid-template-columns:"
        "34px 1fr;grid-template-rows:auto auto;align-items:center;gap:1px 8px;"
        "min-width:170px;padding:7px 9px;background:#0d1216;border:1px solid "
        "var(--border);color:var(--text);text-align:left;font:inherit;cursor:grab}"
        ".fleet-ship-card:active{cursor:grabbing}.fleet-ship-card.selected,"
        ".fleet-ship-card:focus-visible{border-color:var(--orange);"
        "box-shadow:inset 3px 0 var(--orange);outline:0}"
        ".ship-card-id{grid-row:1/3;color:var(--orange);font-size:18px;font-weight:bold}"
        ".ship-card-name{font-size:11px}.fleet-ship-card small{color:var(--muted);"
        "font-size:9px}.placement-hint{margin:8px 0 0;color:var(--muted);font-size:10px}"
        ".placement-form{gap:9px}.placement-form label{gap:5px;font-size:11px}"
        ".placement-form select{padding:7px}.js-enabled .direction-select{display:none}"
        ".heading-controls{display:none}.js-enabled .heading-controls{display:grid;"
        "grid-template-columns:repeat(3,34px);grid-template-rows:repeat(3,30px);"
        "gap:3px;align-items:center;justify-content:center;width:max-content;"
        "padding:6px;border:1px solid var(--border);margin:0}"
        ".heading-controls legend{font-size:10px;color:var(--muted);padding:0 5px}"
        ".heading-controls legend span{color:var(--orange);font-weight:bold}"
        ".heading-controls button{width:34px;height:30px;padding:2px;background:#0d1216;"
        "border:1px solid var(--border);color:var(--text);font:inherit;cursor:pointer}"
        ".heading-controls button:nth-of-type(1){grid-column:2;grid-row:1}"
        ".heading-controls button:nth-of-type(2){grid-column:1;grid-row:2}"
        ".heading-controls button:nth-of-type(3){grid-column:3;grid-row:2}"
        ".heading-controls button:nth-of-type(4){grid-column:2;grid-row:3}"
        ".heading-controls button[aria-pressed=true]{color:var(--orange);"
        "border-color:var(--orange);background:#241912}"
        ".heading-controls button small{display:none}"
    )) {
        return false;
    }

    APPEND(string_buffer_append(
        output,
        ".placement-form .action-button{"
        "padding:10px 13px}.shot-legend{display:flex;gap:13px;flex-wrap:wrap;"
        "padding:0 6px 8px;color:var(--muted);font-size:9px;letter-spacing:.08em}"
        ".shot-legend span{display:flex;align-items:center;gap:5px}"
        ".shot-legend i{font-style:normal;font-weight:bold;font-size:12px}"
        ".legend-hit{color:#ff8651}.legend-miss{color:#8bd5ee}"
        ".shot-hit{background:radial-gradient(circle,#9e4325 0,#54251b 55%,#281b19 100%)"
        "!important;color:#ff9a68;box-shadow:inset 0 0 0 1px #e86b3d}"
        ".shot-miss{background:radial-gradient(circle,#294552 0,#202e36 55%,#1b242a 100%)"
        "!important;color:#9be2f4;box-shadow:inset 0 0 0 1px #52788a}"
        ".shot-marker{font-size:14px!important;font-weight:900;text-shadow:0 0 7px currentColor}"
        ".incoming-hit{box-shadow:inset 0 0 0 2px #ff6845,0 0 8px #b33a20!important}"
        ".incoming-miss .shot-marker{font-size:11px!important}"
        ".outgoing-hit{box-shadow:inset 0 0 0 2px #ff9a45,0 0 8px #bd681f!important}"
        ".outgoing-miss .shot-marker{font-size:11px!important}"
        ".board-panel .board td{transition:background-color .15s ease,box-shadow .15s ease}"
        "@media(max-width:850px){.boards,.placement-layout{grid-template-columns:1fr}}"
        "@media(max-width:520px){.page-shell{margin:12px auto}.panel{padding:10px 7px}"
        ".topbar{height:60px}.board-panel .board th{width:clamp(23px,7vw,32px)}"
        ".board-panel .board td{width:clamp(23px,7vw,32px);height:clamp(23px,7vw,32px)}"
        ".fleet-ship-card{min-width:calc(50% - 4px);flex:1}.heading-controls{"
        "grid-column:1/-1}.placement-form .action-button{grid-column:1/-1}}"
    ));
    APPEND(append_titanfall_reference_styles(output));
    APPEND(append_frontier_shell_styles(output));
    APPEND(append_frontier_panel_styles(output));
    APPEND(append_frontier_map_styles(output));
    APPEND(append_frontier_manifest_styles(output));
    APPEND(append_frontier_combat_styles(output));
    return append_frontier_responsive_styles(output);
}
