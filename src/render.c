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

static bool append_navigation_item(
    StringBuffer *output,
    const char *href,
    const char *label,
    const char *page_path
)
{
    APPEND(string_buffer_append_format(
        output,
        "<a href=\"%s\"%s>%s</a>",
        href,
        strcmp(page_path, href) == 0 ? " aria-current=\"page\"" : "",
        label
    ));
    return true;
}

static bool append_document_start(
    StringBuffer *output,
    const char *title,
    const char *page_path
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
        "</title><link rel=\"stylesheet\" href=\"/style.css\"></head><body>"
        "<a class=\"skip-link\" href=\"#main-content\">Skip to mission content</a>"
        "<header class=\"command-nav\">"
        "<a class=\"command-brand\" href=\"/\" aria-label=\"Frontier Command home\">"
        "<span class=\"brand-mark\" aria-hidden=\"true\">FC</span>"
        "<span class=\"brand-name\">FRONTIER COMMAND"
        "<small>FLEET TACTICAL SIMULATION</small></span></a>"
        "<nav class=\"command-links\" aria-label=\"Main navigation\">"
    ));
    APPEND(append_navigation_item(output, "/", "01 / COMMAND", page_path));
    APPEND(append_navigation_item(
        output, "/place", "02 / DEPLOYMENT", page_path
    ));
    APPEND(append_navigation_item(
        output, "/game", "03 / ENGAGEMENT", page_path
    ));
    APPEND(string_buffer_append(
        output,
        "</nav><div class=\"link-status\"><span class=\"status-pip\" "
        "aria-hidden=\"true\"></span><span>LOCAL LINK</span></div></header>"
        "<main class=\"page-shell\" id=\"main-content\" tabindex=\"-1\">"
    ));
    return true;
}

static bool append_document_end(StringBuffer *output)
{
    return string_buffer_append(
        output,
        "</main><footer><span>FRONTIER COMMAND</span>"
        "<span>LOCAL FLEET SIMULATION // C11 SYSTEMS</span></footer>"
        "</body></html>"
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

static bool append_ship_select(StringBuffer *output, const Board *board)
{
    APPEND(string_buffer_append(
        output,
        "<label class=\"form-field\">SHIP DESIGNATION"
        "<select name=\"ship_id\" id=\"ship-select\" required>"
    ));
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        if (!board_contains_ship(board, ship_id)) {
            APPEND(string_buffer_append_format(
                output,
                "<option value=\"%u\">%02u / %s / %u SECTIONS</option>",
                (unsigned int)ship_id,
                (unsigned int)ship_id,
                board_get_ship_name(ship_id),
                (unsigned int)board_get_ship_length(ship_id)
            ));
        }
    }
    APPEND(string_buffer_append(output, "</select></label>"));
    return true;
}

static bool append_coordinate_select(
    StringBuffer *output,
    const char *name,
    const char *label
)
{
    APPEND(string_buffer_append_format(
        output,
        "<label class=\"form-field\">%s"
        "<select name=\"%s\" id=\"%s-select\" required>",
        label,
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
        "aria-label=\"Friendly fleet placement grid\">"
        "<thead><tr><th scope=\"col\"></th>"
    ));
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        APPEND(string_buffer_append_format(
            output, "<th scope=\"col\">%c</th>", 'A' + column
        ));
    }
    APPEND(string_buffer_append(output, "</tr></thead><tbody>"));
    for (int row = 0; row < BOARD_ROWS; ++row) {
        APPEND(string_buffer_append_format(
            output, "<tr><th scope=\"row\">%02d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &board->cells[row][column];
            if (cell->ship_id == 0) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"placement-water\"><span "
                    "aria-hidden=\"true\">.</span></td>"
                ));
            } else {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"friendly-ship ship-id-%u\" "
                    "aria-label=\"",
                    (unsigned int)cell->ship_id
                ));
                APPEND(string_buffer_append_html_escaped(
                    output, board_get_ship_name(cell->ship_id)
                ));
                APPEND(string_buffer_append_format(
                    output,
                    " at row %02d, column %c\"><span>%u</span></td>",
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
        "<div class=\"board-wrap\"><table class=\"board\" "
        "aria-label=\"Friendly territory, including incoming fire\">"
        "<thead><tr><th scope=\"col\"></th>"
    ));
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        APPEND(string_buffer_append_format(
            output, "<th scope=\"col\">%c</th>", 'A' + column
        ));
    }
    APPEND(string_buffer_append(output, "</tr></thead><tbody>"));
    for (int row = 0; row < BOARD_ROWS; ++row) {
        APPEND(string_buffer_append_format(
            output, "<tr><th scope=\"row\">%02d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &board->cells[row][column];
            if (cell->status == CELL_HIT) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"shot-hit incoming-hit\" "
                    "aria-label=\"Incoming hit\"><span "
                    "class=\"shot-marker\">X</span></td>"
                ));
            } else if (cell->status == CELL_MISS) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"shot-miss incoming-miss\" "
                    "aria-label=\"Incoming miss\"><span "
                    "class=\"shot-marker\">O</span></td>"
                ));
            } else if (cell->ship_id != 0) {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"friendly-ship ship-id-%u\" "
                    "aria-label=\"Friendly ship %u\"><span>%u</span></td>",
                    (unsigned int)cell->ship_id,
                    (unsigned int)cell->ship_id,
                    (unsigned int)cell->ship_id
                ));
            } else {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"water\" aria-label=\"Open water\">"
                    "<span aria-hidden=\"true\">.</span></td>"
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
        "<div class=\"board-wrap\"><table class=\"board\" "
        "aria-label=\"Hostile territory. Untouched ship positions are hidden.\">"
        "<thead><tr><th scope=\"col\"></th>"
    ));
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        APPEND(string_buffer_append_format(
            output, "<th scope=\"col\">%c</th>", 'A' + column
        ));
    }
    APPEND(string_buffer_append(output, "</tr></thead><tbody>"));
    for (int row = 0; row < BOARD_ROWS; ++row) {
        APPEND(string_buffer_append_format(
            output, "<tr><th scope=\"row\">%02d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &game->computer_board.cells[row][column];
            if (cell->status == CELL_HIT) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"shot-hit outgoing-hit\" "
                    "aria-label=\"Player hit\"><span "
                    "class=\"shot-marker\">X</span></td>"
                ));
            } else if (cell->status == CELL_MISS) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"shot-miss outgoing-miss\" "
                    "aria-label=\"Player miss\"><span "
                    "class=\"shot-marker\">O</span></td>"
                ));
            } else if (accepting_shots) {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"target\"><form method=\"post\" action=\"/fire\">"
                    "<input type=\"hidden\" name=\"row\" value=\"%d\">"
                    "<input type=\"hidden\" name=\"column\" value=\"%d\">"
                    "<button aria-label=\"Fire at %c%02d\" "
                    "title=\"Fire at %c%02d\">+</button></form></td>",
                    row,
                    column,
                    'A' + column,
                    row + 1,
                    'A' + column,
                    row + 1
                ));
            } else {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"water\" aria-label=\"Untargeted water\">"
                    "<span aria-hidden=\"true\">.</span></td>"
                ));
            }
        }
        APPEND(string_buffer_append(output, "</tr>"));
    }
    APPEND(string_buffer_append(output, "</tbody></table></div>"));
    return true;
}

static bool append_fleet_manifest(
    StringBuffer *output,
    const Board *board
)
{
    APPEND(string_buffer_append(
        output,
        "<div class=\"manifest-block\"><h2>FLEET MANIFEST</h2>"
        "<ul class=\"fleet-manifest\">"
    ));
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        const bool deployed = board_contains_ship(board, ship_id);
        APPEND(string_buffer_append_format(
            output,
            "<li class=\"manifest-entry%s\"><span class=\"manifest-index\">"
            "%02u</span><span class=\"manifest-name\">%s"
            "<small>%u HULL SECTIONS</small></span><span class=\"manifest-state\">"
            "%s</span></li>",
            deployed ? " is-deployed" : "",
            (unsigned int)ship_id,
            board_get_ship_name(ship_id),
            (unsigned int)board_get_ship_length(ship_id),
            deployed ? "DEPLOYED" : "READY"
        ));
    }
    APPEND(string_buffer_append(output, "</ul></div>"));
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
        output, "Frontier Command // Fleet Simulation", "/"
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"hero\"><p class=\"eyebrow\">FRONTIER COMMAND "
        "/ PILOT CONFIGURATION</p><h1>FLEET TACTICAL "
        "<em>SIMULATION</em></h1><p class=\"hero-copy\">"
        "Configure the engagement parameters and deploy a fleet to the "
        "Frontier defense grid.</p><div class=\"hero-rail\">"
        "<span><i class=\"status-pip\" aria-hidden=\"true\"></i>LOCAL PILOT STATION</span>"
        "<span>SIMULATION LINK // READY</span></div></section>"
    ));
    APPEND(append_notice(output, notice, NULL));
    APPEND(string_buffer_append(
        output,
        "<div class=\"deployment-layout\"><section class=\"panel config-panel\">"
        "<div class=\"panel-heading\"><div><span class=\"section-number\">01</span>"
        "<span>SIMULATION CONFIGURATION</span></div>"
        "<span class=\"panel-state\">SYSTEM READY</span></div>"
        "<form method=\"post\" action=\"/start\" class=\"config-form\">"
        "<label class=\"form-field\">SIMULATION SEED"
        "<input type=\"number\" name=\"seed\" min=\"0\" max=\"4294967295\" "
        "value=\"0\" required inputmode=\"numeric\">"
        "<small>Enter an unsigned integer. 0 selects a seed from system time.</small>"
        "</label><label class=\"form-field\" for=\"difficulty-select\">THREAT PROFILE"
        "<span class=\"difficulty-readout\"><span class=\"difficulty-index\">"
    ));
    APPEND(string_buffer_append_format(output, "%d", (int)difficulty));
    APPEND(string_buffer_append(output, "</span><output>"));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(difficulty)
    ));
    APPEND(string_buffer_append(
        output,
        "</output></span><input type=\"range\" id=\"difficulty-select\" "
        "name=\"difficulty\" min=\"1\" max=\"5\" step=\"1\" value=\""
    ));
    APPEND(string_buffer_append_format(output, "%d", (int)difficulty));
    APPEND(string_buffer_append(
        output,
        "\" required></label><div class=\"difficulty-scale\" "
        "aria-label=\"Difficulty levels\">"
    ));
    for (int level = DIFFICULTY_TRAINING_SIM;
         level <= DIFFICULTY_TITAN_PROTOCOL;
         ++level) {
        APPEND(string_buffer_append_format(
            output,
            "<span class=\"difficulty-step%s\"%s><b>%02d</b>%s</span>",
            level == (int)difficulty ? " is-selected" : "",
            level == (int)difficulty ? " aria-current=\"step\"" : "",
            level,
            difficulty_name((Difficulty)level)
        ));
    }
    APPEND(string_buffer_append(
        output,
        "</div><button class=\"action-button\" type=\"submit\">"
        "<span>AUTHORIZE DEPLOYMENT</span><span aria-hidden=\"true\">&gt;</span>"
        "</button></form></section><aside class=\"panel systems-panel\" "
        "aria-label=\"Simulation system readout\"><div class=\"panel-heading\">"
        "<div><span class=\"section-number\">SYS</span>"
        "<span>SIMULATION READOUT</span></div><span class=\"panel-state\">"
        "ONLINE</span></div><dl class=\"readout-list\">"
        "<div><dt>GRID DIMENSIONS</dt><dd>10 x 10</dd></div>"
        "<div><dt>FLEET COMPLEMENT</dt><dd>05 VESSELS</dd></div>"
        "<div><dt>AVAILABLE HULL</dt><dd>17 SECTIONS</dd></div>"
        "<div><dt>RANDOM SEED</dt><dd>SYSTEM TIME / USER INPUT</dd></div>"
        "</dl><p class=\"systems-note\">All engagement results are resolved "
        "by the local command system. Client-submitted values are validated "
        "before use.</p></aside></div>"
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
    APPEND(append_document_start(
        output, "Frontier Command // Fleet Deployment", "/place"
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"page-heading\"><p class=\"eyebrow\">PILOT "
        "OPERATIONS / FLEET DEPLOYMENT</p><h1>DEPLOY FRIENDLY "
        "<em>VESSELS</em></h1><p>Assign a ship, starting coordinate and "
        "heading. Sections may touch; overlap is not permitted.</p></section>"
    ));
    APPEND(append_notice(output, notice, game->last_message));
    APPEND(string_buffer_append(
        output,
        "<div class=\"placement-layout\"><section class=\"panel board-panel\">"
        "<div class=\"panel-heading\"><div><span class=\"section-number\">"
        "01</span><span>FRIENDLY TERRITORY</span></div>"
        "<span class=\"board-meta\">GRID / 10 x 10</span></div>"
    ));
    APPEND(append_placement_board(output, &game->player_board));
    APPEND(string_buffer_append(
        output,
        "<div class=\"grid-key\"><span><i class=\"key-friendly\" "
        "aria-hidden=\"true\"></i>DEPLOYED HULL</span>"
        "<span>COORDINATES / A-J / 01-10</span></div></section>"
        "<section class=\"panel orders-panel\"><div class=\"panel-heading\">"
        "<div><span class=\"section-number\">02</span>"
        "<span>DEPLOYMENT ORDERS</span></div><span class=\"panel-state\">"
        "SEED / "
    ));
    APPEND(string_buffer_append_format(output, "%u", game->actual_seed));
    APPEND(string_buffer_append(
        output,
        "</span><span class=\"board-meta\">THREAT / "
    ));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(game->difficulty)
    ));
    APPEND(string_buffer_append(output, "</span></div>"));
    APPEND(append_fleet_manifest(output, &game->player_board));
    APPEND(string_buffer_append(
        output,
        "<form method=\"post\" action=\"/place\" class=\"placement-form\">"
    ));
    APPEND(append_ship_select(output, &game->player_board));
    APPEND(append_coordinate_select(output, "row", "START ROW"));
    APPEND(append_coordinate_select(output, "column", "START COLUMN"));
    APPEND(string_buffer_append(
        output,
        "<label class=\"form-field\">HEADING<select name=\"direction\" "
        "id=\"direction-select\" required>"
        "<option value=\"0\">NORTH</option><option value=\"1\">SOUTH</option>"
        "<option value=\"2\">WEST</option><option value=\"3\">EAST</option>"
        "</select></label><button class=\"action-button\" type=\"submit\">"
        "<span>CONFIRM PLACEMENT</span><span aria-hidden=\"true\">&gt;</span>"
        "</button></form><p class=\"orders-note\">Placement is verified by "
        "the command system before the board is changed.</p></section></div>"
    ));
    APPEND(append_document_end(output));
    return true;
}

static unsigned long elapsed_seconds(const GameState *game)
{
    if (game->started_at == (time_t)0) {
        return 0;
    }
    const double seconds = difftime(time(NULL), game->started_at);
    return seconds > 0.0 ? (unsigned long)seconds : 0;
}

static bool append_debrief(
    StringBuffer *output,
    const GameState *game,
    unsigned long elapsed
)
{
    const bool victory = game->result == GAME_RESULT_PLAYER_WIN;
    const unsigned int player_ships =
        board_count_remaining_ships(game->player_ships);
    const unsigned int enemy_ships =
        board_count_remaining_ships(game->computer_ships);
    const unsigned int total_shots =
        game->player_shots_fired + game->computer_shots_fired;
    APPEND(string_buffer_append_format(
        output,
        "<section class=\"panel debrief-panel %s\" aria-labelledby=\"debrief-title\">"
        "<div class=\"debrief-heading\"><div><p class=\"eyebrow\">"
        "SIMULATION COMPLETE / PILOT PERFORMANCE RECORD</p>"
        "<h2 id=\"debrief-title\">%s</h2></div><span class=\"result-stamp\">"
        "%s</span></div><div class=\"debrief-grid\">"
        "<div><small>ELAPSED TIME</small><strong>%02lu:%02lu</strong></div>"
        "<div><small>TOTAL SHOTS</small><strong>%03u</strong></div>"
        "<div><small>FRIENDLY FLEET</small><strong>%02u / 05</strong></div>"
        "<div><small>HOSTILE FLEET</small><strong>%02u / 05</strong></div>"
        "<div><small>SIMULATION SEED</small><strong>%u</strong></div>"
        "<div><small>THREAT PROFILE</small><strong>%s</strong></div>"
        "</div><form method=\"post\" action=\"/restart\">"
        "<button class=\"action-button\" type=\"submit\"><span>NEW DEPLOYMENT</span>"
        "<span aria-hidden=\"true\">&gt;</span></button></form></section>",
        victory ? "is-victory" : "is-defeat",
        victory ? "MISSION SUCCESS" : "MISSION LOST",
        victory ? "VICTORY" : "DEFEAT",
        elapsed / 60,
        elapsed % 60,
        total_shots,
        player_ships,
        enemy_ships,
        game->actual_seed,
        difficulty_name(game->difficulty)
    ));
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
    const unsigned long elapsed = elapsed_seconds(game);
    const unsigned int friendly_ships =
        board_count_remaining_ships(game->player_ships);
    const unsigned int hostile_ships =
        board_count_remaining_ships(game->computer_ships);
    APPEND(append_document_start(
        output, "Frontier Command // Fleet Engagement", "/game"
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"operation-header\"><div class=\"operation-title\">"
        "<p class=\"eyebrow\">OPERATION // FRONTIER GRID</p>"
        "<h1>FLEET <em>ENGAGEMENT</em></h1>"
        "<p>TACTICAL NETWORK / LOCAL SIMULATION</p></div>"
        "<div class=\"operation-status\"><span class=\"status-pip\" "
        "aria-hidden=\"true\"></span><div><small>SIMULATION STATUS</small>"
        "<strong>"
    ));
    APPEND(string_buffer_append(
        output, in_combat ? "ACTIVE" : "COMPLETE"
    ));
    APPEND(string_buffer_append(
        output,
        "</strong></div></div></section>"
    ));
    APPEND(append_notice(output, notice, game->last_message));
    APPEND(string_buffer_append(
        output,
        "<section class=\"operation-readout\" aria-label=\"Operation status\">"
        "<div><small>CURRENT TURN</small><strong>"
    ));
    APPEND(string_buffer_append(
        output,
        game->current_turn == GAME_TURN_PLAYER ? "PLAYER" : "COMPUTER"
    ));
    APPEND(string_buffer_append(
        output,
        "</strong></div><div><small>SIMULATION SEED</small><strong>"
    ));
    APPEND(string_buffer_append_format(output, "%u", game->actual_seed));
    APPEND(string_buffer_append(
        output,
        "</strong></div><div><small>THREAT PROFILE</small><strong>"
    ));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(game->difficulty)
    ));
    APPEND(string_buffer_append(
        output,
        "</strong></div><div><small>GRID SECTOR</small><strong>"
        "A-J / 01-10</strong></div></section>"
    ));

    APPEND(string_buffer_append(
        output,
        "<section class=\"boards\" aria-label=\"Tactical engagement grids\">"
        "<article class=\"panel board-panel\"><div class=\"panel-heading\">"
        "<div><span class=\"section-number\">01</span>"
        "<span>FRIENDLY TERRITORY</span></div><span class=\"board-meta\">"
        "DEFENSIVE GRID</span></div>"
    ));
    APPEND(string_buffer_append(
        output,
        "<div class=\"shot-legend\"><span><i class=\"legend-friendly\" "
        "aria-hidden=\"true\"></i>FRIENDLY HULL</span>"
        "<span><i class=\"legend-impact\" aria-hidden=\"true\">X</i>"
        "INCOMING HIT</span><span><i class=\"legend-splash\" "
        "aria-hidden=\"true\">O</i>INCOMING MISS</span></div>"
    ));
    APPEND(append_friendly_board(output, &game->player_board));
    APPEND(string_buffer_append(
        output,
        "</article><article class=\"panel board-panel\"><div class=\"panel-heading\">"
        "<div><span class=\"section-number\">02</span>"
        "<span>HOSTILE TERRITORY</span></div><span class=\"board-meta\">"
        "TARGET GRID</span></div>"
    ));
    APPEND(string_buffer_append(
        output,
        "<div class=\"shot-legend\"><span><i class=\"legend-target\" "
        "aria-hidden=\"true\">+</i>SELECT TO FIRE</span>"
        "<span><i class=\"legend-impact\" aria-hidden=\"true\">X</i>"
        "PLAYER HIT</span><span><i class=\"legend-splash\" "
        "aria-hidden=\"true\">O</i>PLAYER MISS</span></div>"
    ));
    APPEND(append_hostile_board(output, game));
    APPEND(string_buffer_append(output, "</article></section>"));

    APPEND(string_buffer_append_format(
        output,
        "<section class=\"telemetry-strip\" aria-label=\"Engagement telemetry\">"
        "<div class=\"telemetry-item\"><small>ELAPSED TIME</small>"
        "<strong>%02lu:%02lu</strong><span>AT LAST PAGE UPDATE</span></div>"
        "<div class=\"telemetry-item shot-readout\"><small>PLAYER SHOTS</small>"
        "<strong>%03u</strong><span class=\"case-track\" aria-hidden=\"true\">",
        elapsed / 60,
        elapsed % 60,
        game->player_shots_fired
    ));
    for (unsigned int shell = 0; shell < 10; ++shell) {
        APPEND(string_buffer_append(
            output,
            shell < game->player_shots_fired
                ? "<i class=\"shell-case is-spent\"></i>"
                : "<i class=\"shell-case\"></i>"
        ));
    }
    APPEND(string_buffer_append(
        output,
        "</span></div><div class=\"telemetry-item\"><small>COMPUTER SHOTS</small>"
        "<strong>"
    ));
    APPEND(string_buffer_append_format(
        output, "%03u</strong><span>INCOMING FIRE</span></div>",
        game->computer_shots_fired
    ));
    APPEND(string_buffer_append(
        output,
        "<div class=\"telemetry-item\"><small>FRIENDLY FLEET</small><strong>"
    ));
    APPEND(string_buffer_append_format(
        output, "%02u / 05</strong><span>VESSELS OPERATIONAL</span></div>",
        friendly_ships
    ));
    APPEND(string_buffer_append(
        output,
        "<div class=\"telemetry-item\"><small>HOSTILE FLEET</small><strong>"
    ));
    APPEND(string_buffer_append_format(
        output, "%02u / 05</strong><span>VESSELS REMAINING</span></div>"
        "</section>",
        hostile_ships
    ));

    if (game->phase == GAME_PHASE_FINISHED) {
        APPEND(append_debrief(output, game, elapsed));
    }
    APPEND(append_document_end(output));
    return true;
}

bool render_stylesheet(StringBuffer *output)
{
    if (output == NULL) {
        return false;
    }
    if (!string_buffer_append(
        output,
        ":root{color-scheme:dark;--bg:#101419;--surface:#171e24;"
        "--panel:#202931;--panel-raised:#27323b;--grid:#1c252c;"
        "--border:#46525b;--text:#e8eaec;--secondary:#a3abb1;"
        "--muted:#75818a;--orange:#e88b3a;--amber:#d4a15b;"
        "--friendly:#6e9fb9;--friendly-deep:#263d49;"
        "--warning:#c65b48;--focus:#f4c18b}"
        "*{box-sizing:border-box}html{background:var(--bg);scroll-behavior:smooth}"
        "body{margin:0;min-height:100vh;background:var(--bg);color:var(--text);"
        "font-family:\"Bahnschrift\",\"Arial Narrow\",\"Segoe UI\",sans-serif;"
        "font-size:16px;line-height:1.45;letter-spacing:.015em;"
        "background-image:linear-gradient(90deg,transparent 0,transparent 49px,"
        "#ffffff05 50px,transparent 51px),"
        "repeating-linear-gradient(0deg,#ffffff03 0 1px,transparent 1px 5px)}"
        "a{color:inherit}.skip-link{position:absolute;left:12px;top:-60px;z-index:5;"
        "padding:10px 14px;background:var(--orange);color:#171717;font-weight:700}"
        ".skip-link:focus{top:8px}.command-nav{width:min(1480px,94vw);min-height:66px;"
        "margin:0 auto 18px;display:flex;align-items:center;gap:26px;"
        "border-bottom:1px solid var(--border)}.command-brand{display:flex;"
        "align-items:center;gap:10px;text-decoration:none;flex:none}"
        ".brand-mark{display:grid;place-items:center;width:34px;height:34px;"
        "border:1px solid var(--orange);color:var(--orange);font-family:Consolas,"
        "\"Courier New\",monospace;font-size:13px;font-weight:700;clip-path:"
        "polygon(0 0,100% 0,100% 72%,72% 100%,0 100%)}.brand-name{font-size:12px;"
        "font-weight:800;letter-spacing:.11em}.brand-name small{display:block;"
        "margin-top:2px;color:var(--muted);font-family:Consolas,\"Courier New\","
        "monospace;font-size:9px;font-weight:400;letter-spacing:.12em}"
    )) {
        return false;
    }

    APPEND(string_buffer_append(
        output,
        ".command-links{display:flex;align-self:stretch;align-items:stretch;gap:4px;"
        "margin-left:auto}.command-links a{position:relative;display:flex;"
        "align-items:center;padding:0 12px;color:var(--secondary);font-family:"
        "Consolas,\"Courier New\",monospace;font-size:10px;letter-spacing:.08em;"
        "text-decoration:none}.command-links a:hover,.command-links a:focus-visible,"
        ".command-links a[aria-current=page]{color:var(--text);background:"
        "#ffffff08}.command-links a[aria-current=page]:after{position:absolute;"
        "right:12px;bottom:-1px;left:12px;height:2px;background:var(--orange);"
        "content:\"\"}.link-status{display:flex;align-items:center;gap:7px;"
        "color:var(--muted);font-family:Consolas,\"Courier New\",monospace;"
        "font-size:10px;letter-spacing:.1em;white-space:nowrap}.status-pip{"
        "display:inline-block;width:7px;height:7px;background:var(--friendly);"
        "transform:rotate(45deg)}.page-shell{width:min(1480px,94vw);min-height:"
        "calc(100vh - 130px);margin:0 auto 28px}.hero{position:relative;"
        "padding:clamp(22px,4vw,48px) clamp(18px,4vw,52px);margin-bottom:14px;"
        "border-left:3px solid var(--orange);background:linear-gradient(90deg,"
        "#202931 0,#171e24 58%,#101419 100%)}.hero:after{position:absolute;"
        "right:0;bottom:0;width:28%;height:1px;background:var(--border);"
        "content:\"\"}.eyebrow,.panel-heading,.board-meta,footer,.hero-rail,"
        ".section-number,.panel-state,.grid-key,.shot-legend,.telemetry-item small,"
        ".telemetry-item span,.debrief-grid small,.result-stamp{font-family:"
        "Consolas,\"Courier New\",monospace;font-size:10px;letter-spacing:.12em}"
        ".eyebrow{margin:0;color:var(--amber);font-weight:700}.hero h1,.page-heading h1,"
        ".operation-title h1{margin:10px 0 8px;font-size:clamp(34px,5vw,62px);"
        "font-weight:800;line-height:.98;letter-spacing:.025em;text-transform:uppercase}"
        ".hero h1 em,.page-heading h1 em,.operation-title h1 em{color:var(--orange);"
        "font-style:normal}.hero-copy,.page-heading>p:last-child{max-width:680px;"
        "margin:0;color:var(--secondary);font-size:16px}.hero-rail{display:flex;"
        "flex-wrap:wrap;gap:24px;margin-top:24px;color:var(--muted)}"
        ".hero-rail span{display:flex;align-items:center;gap:8px}.page-heading{"
        "margin:20px 0 14px;padding-left:14px;border-left:2px solid var(--orange)}"
        ".page-heading h1{font-size:clamp(30px,4vw,48px)}.page-heading>p:last-child{"
        "font-size:14px}.deployment-layout{display:grid;grid-template-columns:"
        "minmax(0,1.35fr) minmax(280px,.65fr);gap:14px;align-items:stretch}"
        ".panel{position:relative;min-width:0;padding:16px;background:var(--surface);"
        "border:1px solid var(--border);border-left:2px solid var(--border)}"
        ".panel:before{position:absolute;top:-1px;left:-2px;width:34px;height:3px;"
        "background:var(--orange);content:\"\"}.panel:after{position:absolute;top:-1px;"
        "right:-1px;width:11px;height:11px;background:var(--amber);clip-path:"
        "polygon(0 0,100% 0,100% 100%);content:\"\";opacity:.65}"
        ".panel-heading{display:flex;"
        "justify-content:space-between;align-items:center;gap:12px;min-height:30px;"
        "padding-bottom:10px;margin-bottom:14px;border-bottom:1px solid var(--border);"
        "color:var(--secondary);font-weight:700}.panel-heading>div{display:flex;"
        "align-items:center;gap:9px}.section-number{color:var(--orange)}"
        ".panel-state{color:var(--friendly);font-weight:700;text-align:right}"
    ));

    APPEND(string_buffer_append(
        output,
        ".form-field{display:grid;gap:8px;color:var(--secondary);font-family:"
        "Consolas,\"Courier New\",monospace;font-size:10px;font-weight:700;"
        "letter-spacing:.1em}.form-field input,.form-field select{width:100%;"
        "min-height:44px;padding:10px 12px;border:1px solid var(--border);"
        "border-radius:0;background:#11171c;color:var(--text);font:500 15px "
        "\"Bahnschrift\",\"Arial Narrow\",\"Segoe UI\",sans-serif;letter-spacing:.02em}"
        ".form-field input:focus-visible,.form-field select:focus-visible,"
        ".action-button:focus-visible,.target button:focus-visible,a:focus-visible{"
        "outline:2px solid var(--focus);outline-offset:2px}.form-field small{"
        "color:var(--muted);font:12px/1.5 \"Bahnschrift\",\"Segoe UI\",sans-serif;"
        "letter-spacing:0}.config-form{display:grid;gap:18px;max-width:760px}"
        ".difficulty-readout{display:flex;align-items:center;gap:10px;color:var(--text);"
        "font:700 15px \"Bahnschrift\",\"Arial Narrow\",\"Segoe UI\",sans-serif;"
        "letter-spacing:.06em;text-transform:uppercase}.difficulty-index{display:grid;"
        "place-items:center;width:32px;height:32px;border:1px solid var(--orange);"
        "color:var(--orange);font:700 13px Consolas,\"Courier New\",monospace}"
        "input[type=range]{width:100%;height:28px;margin:0;accent-color:var(--orange);"
        "cursor:pointer}.difficulty-scale{display:grid;grid-template-columns:"
        "repeat(5,minmax(0,1fr));gap:5px}.difficulty-step{display:flex;flex-direction:"
        "column;gap:4px;min-height:48px;padding:7px 5px;border-top:2px solid "
        "var(--border);color:var(--muted);font:9px/1.3 Consolas,\"Courier New\","
        "monospace;letter-spacing:.04em;text-transform:uppercase}.difficulty-step b{"
        "font-size:10px}.difficulty-step.is-selected{border-color:var(--orange);"
        "background:linear-gradient(180deg,#e88b3a14,transparent);color:var(--amber)}"
        ".action-button{display:inline-flex;justify-content:space-between;align-items:"
        "center;gap:20px;min-height:46px;width:fit-content;padding:0 15px;border:1px "
        "solid var(--orange);border-radius:0;background:var(--orange);color:#171717;"
        "font:800 12px Consolas,\"Courier New\",monospace;letter-spacing:.09em;"
        "text-align:left;text-decoration:none;cursor:pointer}.action-button:hover{"
        "background:#f0a256;border-color:#f0a256}.action-button span:last-child{"
        "font-size:17px}.readout-list{margin:0}.readout-list>div{display:grid;"
        "grid-template-columns:minmax(0,1fr) auto;gap:12px;padding:12px 0;"
        "border-bottom:1px solid #35414a}.readout-list dt{color:var(--muted);"
        "font:10px Consolas,\"Courier New\",monospace;letter-spacing:.09em}"
        ".readout-list dd{margin:0;color:var(--text);font:700 13px Consolas,"
        "\"Courier New\",monospace;text-align:right}.systems-note,.orders-note{"
        "margin:16px 0 0;color:var(--muted);font-size:12px;line-height:1.6}"
        ".notice{display:flex;align-items:flex-start;gap:10px;padding:11px 13px;"
        "margin:0 0 14px;border:1px solid #594436;border-left:3px solid var(--amber);"
        "background:#211e1a;color:var(--text);font-size:14px}.notice-mark{display:"
        "grid;place-items:center;flex:none;width:19px;height:19px;border:1px solid "
        "var(--amber);color:var(--amber);font:700 12px Consolas,monospace}"
    ));

    APPEND(string_buffer_append(
        output,
        ".placement-layout{display:grid;grid-template-columns:minmax(0,1.05fr) "
        "minmax(360px,.95fr);gap:14px;align-items:start}.board-panel,.orders-panel{"
        "margin:0}.board-wrap{max-width:100%;overflow:auto}.board{width:auto;"
        "margin:0 auto;border-collapse:collapse;table-layout:fixed;font-family:"
        "Consolas,\"Courier New\",monospace}.board th{width:clamp(25px,2.4vw,34px);"
        "height:27px;color:var(--muted);font-size:10px;font-weight:400;text-align:"
        "center}.board th:first-child{width:30px}.board td{width:clamp(28px,2.75vw,39px);"
        "height:clamp(28px,2.75vw,39px);padding:0;border:1px solid #3a454d;"
        "background:var(--grid);color:var(--muted);font-size:13px;text-align:center}"
        ".board td span{display:grid;place-items:center;width:100%;height:100%}"
        ".placement-water{background:repeating-linear-gradient(135deg,#1c252c 0 5px,"
        "#202a32 5px 6px)!important}.friendly-ship{border-color:#63899b!important;"
        "background:repeating-linear-gradient(135deg,#263d49 0 5px,#2c4653 5px 7px)"
        "!important;color:#d2e7ef!important;font-weight:700}.ship-id-2{"
        "background:repeating-linear-gradient(0deg,#263d49 0 5px,#304c58 5px 7px)"
        "!important}.ship-id-3{border-style:double!important}.ship-id-4{"
        "background:repeating-linear-gradient(45deg,#263d49 0 5px,#304551 5px 7px)"
        "!important}.ship-id-5{border-style:dashed!important}.water{color:#64717a}"
        ".shot-hit{background:#38241e!important;color:#fff0e5!important}"
        ".incoming-hit{border-color:var(--warning)!important;background:"
        "repeating-linear-gradient(135deg,#39241f 0 5px,#472922 5px 7px)!important}"
        ".outgoing-hit{border-color:var(--orange)!important;background:"
        "repeating-linear-gradient(45deg,#39291d 0 5px,#49311f 5px 7px)!important}"
        ".shot-miss{background:#202a30!important;color:#c4cbd0!important}"
        ".incoming-miss{border-style:dashed!important;border-color:#82919a!important}"
        ".outgoing-miss{border-style:dotted!important;border-color:var(--friendly)!important}"
        ".shot-marker{font:700 15px Consolas,\"Courier New\",monospace}.target{padding:0!important}"
        ".target form{width:100%;height:100%}.target button{width:100%;height:100%;"
        "min-width:28px;min-height:28px;padding:0;border:0;background:transparent;"
        "color:#63717a;font:13px Consolas,\"Courier New\",monospace;cursor:pointer}"
        ".target button:hover,.target button:focus-visible{background:#364751;"
        "color:var(--focus);outline:2px solid var(--orange);outline-offset:-2px}"
        ".grid-key{display:flex;justify-content:space-between;gap:10px;margin-top:11px;"
        "color:var(--muted);font-size:9px}.grid-key span{display:flex;align-items:"
        "center;gap:7px}.key-friendly,.legend-friendly{display:inline-block;width:10px;"
        "height:10px;border:1px solid var(--friendly);background:var(--friendly-deep)}"
        ".manifest-block h2{margin:0 0 8px;color:var(--secondary);font:700 10px "
        "Consolas,\"Courier New\",monospace;letter-spacing:.12em}.fleet-manifest{"
        "display:grid;gap:5px;padding:0;margin:0 0 14px;list-style:none}"
        ".manifest-entry{display:grid;grid-template-columns:30px minmax(0,1fr) auto;"
        "align-items:center;gap:9px;min-height:50px;padding:6px 8px;border:1px solid "
        "var(--border);border-left:2px solid var(--amber);background:#12181d}"
        ".manifest-entry.is-deployed{border-left-color:var(--friendly);opacity:.76}"
        ".manifest-index{color:var(--orange);font:700 14px Consolas,\"Courier New\","
        "monospace}.manifest-name{color:var(--text);font-size:13px;font-weight:700;"
        "text-transform:uppercase}.manifest-name small{display:block;margin-top:3px;"
        "color:var(--muted);font:9px Consolas,\"Courier New\",monospace;letter-spacing:.08em}"
        ".manifest-state{color:var(--amber);font:9px Consolas,\"Courier New\",monospace;"
        "letter-spacing:.08em}.is-deployed .manifest-state{color:var(--friendly)}"
    ));

    APPEND(string_buffer_append(
        output,
        ".placement-form{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));"
        "gap:11px;align-items:end;padding-top:13px;border-top:1px solid var(--border)}"
        ".placement-form .form-field:first-child,.placement-form .action-button{"
        "grid-column:1/-1}.placement-form .form-field select{min-height:40px;padding:8px;"
        "font-size:13px}.placement-form .action-button{width:100%}.shot-legend{"
        "display:flex;flex-wrap:wrap;gap:12px;padding:0 0 10px;color:var(--muted);"
        "font-size:9px}.shot-legend span{display:inline-flex;align-items:center;gap:6px}"
        ".legend-impact,.legend-splash,.legend-target{display:inline-grid;place-items:"
        "center;width:16px;height:16px;border:1px solid var(--border);font:700 10px "
        "Consolas,monospace;font-style:normal}.legend-impact{border-color:var(--orange);"
        "color:var(--orange)}.legend-splash{border-style:dashed;color:var(--friendly)}"
        ".legend-target{color:var(--amber)}.operation-header{display:flex;"
        "justify-content:space-between;align-items:center;gap:20px;padding:12px 4px 14px;"
        "border-bottom:1px solid var(--border)}.operation-title h1{margin:7px 0;"
        "font-size:clamp(31px,4vw,48px)}.operation-title>p:last-child{margin:0;"
        "color:var(--muted);font:10px Consolas,\"Courier New\",monospace;"
        "letter-spacing:.09em}.operation-status{display:flex;align-items:center;"
        "gap:11px;padding:11px 14px;border-left:2px solid var(--friendly);"
        "background:var(--surface)}.operation-status .status-pip{width:9px;height:9px}"
        ".operation-status small,.operation-status strong{display:block}"
        ".operation-status small{margin-bottom:4px;color:var(--muted);font:9px "
        "Consolas,\"Courier New\",monospace;letter-spacing:.1em}.operation-status strong{"
        "font:700 13px Consolas,\"Courier New\",monospace;letter-spacing:.08em}"
        ".operation-readout{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));"
        "margin:12px 0;background:var(--surface);border:1px solid var(--border)}"
        ".operation-readout>div{min-height:58px;padding:9px 13px;border-right:1px solid "
        "var(--border)}.operation-readout>div:last-child{border-right:0}"
        ".operation-readout small,.operation-readout strong{display:block}"
        ".operation-readout small{margin-bottom:5px;color:var(--muted);font:9px "
        "Consolas,\"Courier New\",monospace;letter-spacing:.1em}.operation-readout strong{"
        "font:700 13px Consolas,\"Courier New\",monospace;color:var(--text)}"
        ".boards{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}"
        ".boards .board-panel{padding:14px 10px}.boards .board th{width:clamp(24px,2.2vw,32px)}"
        ".boards .board th:first-child{width:27px}.boards .board td{width:clamp(28px,2.65vw,38px);"
        "height:clamp(28px,2.65vw,38px)}"
    ));

    APPEND(string_buffer_append(
        output,
        ".telemetry-strip{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));"
        "margin:14px 0;background:var(--border);border:1px solid var(--border);"
        "gap:1px}.telemetry-item{display:flex;flex-direction:column;justify-content:"
        "center;min-height:92px;padding:11px 13px;background:var(--surface)}"
        ".telemetry-item small{color:var(--muted);font-size:9px}.telemetry-item strong{"
        "margin:4px 0;color:var(--text);font:700 23px Consolas,\"Courier New\",monospace;"
        "letter-spacing:.03em}.telemetry-item span{color:var(--muted);font-size:8px}"
        ".shot-readout strong{color:var(--orange)}.case-track{display:flex;gap:4px;"
        "min-height:12px;margin-top:5px}.shell-case{position:relative;display:inline-block;"
        "width:6px;height:11px;border:1px solid #65717a;background:#323d45;clip-path:"
        "polygon(20% 0,80% 0,100% 22%,100% 100%,0 100%,0 22%)}"
        ".shell-case.is-spent{border-color:var(--orange);background:#986031}"
        ".debrief-panel{margin-top:14px;padding:18px;border-left-color:var(--orange)}"
        ".debrief-panel.is-defeat{border-left-color:var(--warning)}.debrief-heading{"
        "display:flex;justify-content:space-between;align-items:center;gap:16px;"
        "padding-bottom:12px;border-bottom:1px solid var(--border)}.debrief-heading h2{"
        "margin:6px 0 0;color:var(--orange);font-size:clamp(24px,3vw,34px);"
        "letter-spacing:.04em}.is-defeat .debrief-heading h2{color:var(--warning)}"
        ".result-stamp{padding:8px 10px;border:1px solid var(--orange);color:var(--orange);"
        "font-weight:700}.is-defeat .result-stamp{border-color:var(--warning);"
        "color:var(--warning)}.debrief-grid{display:grid;grid-template-columns:"
        "repeat(3,minmax(0,1fr));gap:1px;margin:14px 0;background:var(--border);"
        "border:1px solid var(--border)}.debrief-grid>div{min-height:66px;padding:10px;"
        "background:#171e24}.debrief-grid small,.debrief-grid strong{display:block}"
        ".debrief-grid small{color:var(--muted);font-size:9px}.debrief-grid strong{"
        "margin-top:6px;font:700 14px Consolas,\"Courier New\",monospace}"
        ".debrief-panel .action-button{margin-top:2px}.command-nav a:focus-visible,"
        ".action-button:focus-visible,.target button:focus-visible{outline-offset:3px}"
    ));

    return string_buffer_append(
        output,
        "footer{display:flex;justify-content:space-between;gap:14px;width:min(1480px,94vw);"
        "margin:0 auto;padding:13px 0 18px;border-top:1px solid var(--border);"
        "color:var(--muted);font-size:9px}"
        "@media(max-width:820px){.boards{grid-template-columns:1fr}"
        ".boards .board td{width:clamp(31px,4.2vw,40px);height:clamp(31px,4.2vw,40px)}"
        ".placement-layout{grid-template-columns:1fr}.placement-layout .board-panel{"
        "max-width:720px;width:100%;margin:0 auto}.placement-layout .orders-panel{"
        "max-width:720px;width:100%;margin:0 auto}}"
        "@media(max-width:760px){.deployment-layout{grid-template-columns:1fr}"
        ".systems-panel{min-height:0}.operation-readout{grid-template-columns:"
        "repeat(2,minmax(0,1fr))}.operation-readout>div:nth-child(2){border-right:0}"
        ".operation-readout>div:nth-child(-n+2){border-bottom:1px solid var(--border)}"
        ".telemetry-strip{grid-template-columns:repeat(2,minmax(0,1fr))}"
        ".telemetry-item:last-child{grid-column:1/-1}}"
        "@media(max-width:620px){.command-nav{width:96vw;flex-wrap:wrap;gap:6px;"
        "padding:9px 0 0;margin-bottom:14px}.command-brand{margin-right:auto}"
        ".link-status{font-size:9px}.command-links{order:3;width:100%;height:38px;"
        "margin:0;border-top:1px solid #35414a}.command-links a{justify-content:center;"
        "flex:1;padding:0 4px;font-size:9px}.command-links a[aria-current=page]:after{"
        "right:4px;left:4px}.page-shell{width:96vw}.hero{padding:22px 16px}"
        ".hero h1{font-size:clamp(30px,9vw,44px)}.hero-rail{gap:9px 16px;"
        "font-size:8px}.panel{padding:12px 9px}.boards .panel-heading{align-items:flex-start}"
        ".board-panel .board th{width:clamp(22px,6.4vw,29px)}"
        ".board-panel .board th:first-child{width:24px}"
        ".boards .board td{width:clamp(23px,6.5vw,32px);height:clamp(23px,6.5vw,32px)}"
        ".shot-marker{font-size:12px}.shot-legend{gap:7px;font-size:8px}"
        ".operation-header{align-items:flex-start}.operation-status{padding:8px}"
        ".operation-readout>div{padding:8px}.operation-readout strong{font-size:11px}"
        ".telemetry-item{min-height:80px;padding:9px}.telemetry-item strong{font-size:20px}"
        ".debrief-grid{grid-template-columns:repeat(2,minmax(0,1fr))}"
        ".debrief-heading{align-items:flex-start}.result-stamp{font-size:8px}"
        "footer{width:96vw;font-size:8px}}"
        "@media(max-width:400px){.brand-name{font-size:10px}.link-status{font-size:8px}"
        ".difficulty-scale{grid-template-columns:repeat(2,minmax(0,1fr))}"
        ".difficulty-step:last-child{grid-column:1/-1}.placement-form{grid-template-columns:1fr}"
        ".placement-form .form-field:first-child,.placement-form .action-button{"
        "grid-column:1}.operation-title h1{font-size:29px}.operation-readout small{"
        "font-size:8px}.operation-readout strong{font-size:10px}.telemetry-strip{"
        "grid-template-columns:1fr 1fr}.debrief-grid{grid-template-columns:1fr 1fr}"
        "footer{flex-direction:column;gap:4px}}"
        "@media(prefers-reduced-motion:reduce){*,*::before,*::after{"
        "scroll-behavior:auto!important;animation:none!important;transition:none!important}}"
    );
}
