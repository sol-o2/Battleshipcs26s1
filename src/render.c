#include "render.h"

#include "board.h"

#include <stdio.h>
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
    bool refresh
)
{
    APPEND(string_buffer_append(
        output,
        "<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
    ));
    if (refresh) {
        APPEND(string_buffer_append(
            output,
            "<meta http-equiv=\"refresh\" content=\"1;url=/game\">"
        ));
    }
    APPEND(string_buffer_append(output, "<title>"));
    APPEND(string_buffer_append_html_escaped(output, title));
    APPEND(string_buffer_append(
        output,
        "</title><link rel=\"stylesheet\" href=\"/style.css\"></head><body>"
        "<header class=\"topbar\"><a class=\"brand\" href=\"/\">"
        "<span class=\"brand-mark\">BS</span><span>BATTLESHIP"
        "<small>TACTICAL SYSTEMS / 01</small></span></a>"
        "<span class=\"topbar-status\">LOCAL DEFENSE NETWORK "
        "<i class=\"status-light\"></i> ONLINE</span></header>"
        "<main class=\"page-shell\">"
    ));
    return true;
}

static bool append_document_end(StringBuffer *output)
{
    return string_buffer_append(
        output,
        "</main><footer>TACTICAL COMMAND // LOCAL SIMULATION</footer>"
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
    APPEND(string_buffer_append(output, "<p class=\"notice\" role=\"status\">"));
    APPEND(string_buffer_append_html_escaped(output, notice));
    APPEND(string_buffer_append(output, "</p>"));
    return true;
}

static bool append_ship_select(StringBuffer *output, const Board *board)
{
    APPEND(string_buffer_append(
        output,
        "<label>Ship <select name=\"ship_id\" required>"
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
                "<option value=\"%u\">%s (%u sections)</option>",
                (unsigned int)ship_id,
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

static bool append_coordinate_select(StringBuffer *output, const char *name)
{
    APPEND(string_buffer_append_format(
        output,
        "<label>%s <select name=\"%s\" required>",
        name,
        name
    ));
    for (unsigned int coordinate = 0; coordinate < BOARD_ROWS; ++coordinate) {
        APPEND(string_buffer_append_format(
            output,
            "<option value=\"%u\">%u</option>",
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
        "<div class=\"board-wrap\"><table class=\"board\" "
        "aria-label=\"Your ship placement board\"><thead><tr><th></th>"
    ));
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        APPEND(string_buffer_append_format(
            output, "<th>%c</th>", 'A' + column
        ));
    }
    APPEND(string_buffer_append(output, "</tr></thead><tbody>"));
    for (int row = 0; row < BOARD_ROWS; ++row) {
        APPEND(string_buffer_append_format(
            output, "<tr><th>%d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &board->cells[row][column];
            if (cell->ship_id == 0) {
                APPEND(string_buffer_append(
                    output, "<td class=\"water\"><span>.</span></td>"
                ));
            } else {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"friendly-ship\"><span>%u</span></td>",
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
            output, "<tr><th>%d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &board->cells[row][column];
            if (cell->status == CELL_HIT) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"hit\" title=\"Incoming hit\"><span>X</span></td>"
                ));
            } else if (cell->status == CELL_MISS) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"miss\" title=\"Incoming miss\"><span>.</span></td>"
                ));
            } else if (cell->ship_id != 0) {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"friendly-ship\"><span>%u</span></td>",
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
        "<div class=\"board-wrap\"><table class=\"board\" "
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
            output, "<tr><th>%d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &game->computer_board.cells[row][column];
            if (cell->status == CELL_HIT) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"hit\" title=\"Confirmed hit\"><span>X</span></td>"
                ));
            } else if (cell->status == CELL_MISS) {
                APPEND(string_buffer_append(
                    output,
                    "<td class=\"miss\" title=\"Miss\"><span>.</span></td>"
                ));
            } else if (accepting_shots) {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"target\"><form method=\"post\" action=\"/fire\">"
                    "<input type=\"hidden\" name=\"row\" value=\"%d\">"
                    "<input type=\"hidden\" name=\"column\" value=\"%d\">"
                    "<button aria-label=\"Fire at row %d column %d\" "
                    "title=\"Fire at row %d, column %d\">+</button></form></td>",
                    row,
                    column,
                    row + 1,
                    column + 1,
                    row + 1,
                    column + 1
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
    APPEND(append_document_start(output, "Battleship // Deployment", false));
    APPEND(string_buffer_append(
        output,
        "<section class=\"hero\"><p class=\"eyebrow\">FLEET COMMAND / "
        "DEPLOYMENT CONTROL</p><h1>TACTICAL <em>ENGAGEMENT</em></h1>"
        "<p class=\"lede\">Configure your defense simulation and prepare "
        "to deploy the fleet.</p></section><section class=\"panel config-panel\">"
        "<div class=\"panel-heading\"><span>01 / MISSION PARAMETERS</span>"
        "<span class=\"panel-code\">SYS-READY</span></div>"
    ));
    APPEND(append_notice(output, notice, NULL));
    APPEND(string_buffer_append(
        output,
        "<form method=\"post\" action=\"/start\" class=\"config-form\">"
        "<label>Random seed <input type=\"number\" name=\"seed\" min=\"0\" "
        "max=\"4294967295\" value=\"0\" required></label>"
        "<p class=\"field-help\">Seed 0 selects a seed from system time. "
        "Any other unsigned integer is used directly.</p>"
        "<label>Threat profile <span class=\"selected-difficulty\">"
    ));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(difficulty)
    ));
    APPEND(string_buffer_append(
        output,
        "</span><input type=\"range\" name=\"difficulty\" min=\"1\" max=\"5\" "
        "value=\""
    ));
    APPEND(string_buffer_append_format(output, "%d", (int)difficulty));
    APPEND(string_buffer_append(
        output,
        "\" required></label><div class=\"difficulty-scale\">"
        "<span>1 / TRAINING SIM</span><span>2 / CERTIFIED GRUNT</span>"
        "<span>3 / PILOT</span><span>4 / PREDATOR</span>"
        "<span>5 / TITAN PROTOCOL</span></div>"
        "<button class=\"action-button\" type=\"submit\">INITIALIZE "
        "DEPLOYMENT <span>&gt;</span></button></form></section>"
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
    APPEND(append_document_start(output, "Battleship // Fleet Placement", false));
    APPEND(string_buffer_append(
        output,
        "<section class=\"page-heading\"><p class=\"eyebrow\">02 / "
        "FLEET PLACEMENT</p><h1>DEPLOY YOUR <em>VESSELS</em></h1>"
        "<p>Choose an unplaced ship, its bow coordinate, and heading. "
        "Ships may touch; overlap is prohibited.</p></section>"
    ));
    APPEND(append_notice(output, notice, game->last_message));
    APPEND(string_buffer_append(
        output,
        "<section class=\"panel\"><div class=\"panel-heading\">"
        "<span>FRIENDLY TERRITORY</span><span>SEED "
    ));
    APPEND(string_buffer_append_format(output, "%u", game->actual_seed));
    APPEND(string_buffer_append(
        output,
        "</span><span>THREAT "
    ));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(game->difficulty)
    ));
    APPEND(string_buffer_append(output, "</span></div>"));
    APPEND(append_placement_board(output, &game->player_board));
    APPEND(string_buffer_append(output, "</section><section class=\"panel\">"));
    APPEND(string_buffer_append(
        output,
        "<div class=\"panel-heading\"><span>DEPLOYMENT ORDERS</span>"
        "<span>ROWS / COLUMNS: 1-10</span></div>"
        "<div class=\"fleet-list\"><h2>Ships remaining</h2><ul>"
    ));
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        if (!board_contains_ship(&game->player_board, ship_id)) {
            APPEND(string_buffer_append_format(
                output,
                "<li>%s / %u sections</li>",
                board_get_ship_name(ship_id),
                (unsigned int)board_get_ship_length(ship_id)
            ));
        }
    }
    APPEND(string_buffer_append(
        output,
        "</ul></div><form method=\"post\" action=\"/place\" "
        "class=\"placement-form\">"
    ));
    APPEND(append_ship_select(output, &game->player_board));
    APPEND(append_coordinate_select(output, "row"));
    APPEND(append_coordinate_select(output, "column"));
    APPEND(string_buffer_append(
        output,
        "<label>Heading <select name=\"direction\" required>"
        "<option value=\"0\">North</option><option value=\"1\">South</option>"
        "<option value=\"2\">West</option><option value=\"3\">East</option>"
        "</select></label><button class=\"action-button\" type=\"submit\">"
        "CONFIRM PLACEMENT <span>&gt;</span></button></form></section>"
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
    APPEND(append_document_start(
        output, "Battleship // Combat", in_combat
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"page-heading\"><p class=\"eyebrow\">03 / "
        "COMBAT OPERATIONS</p><h1>ENGAGE THE <em>HOSTILE FLEET</em></h1>"
        "</section>"
    ));
    APPEND(append_notice(output, notice, game->last_message));

    time_t now = time(NULL);
    double elapsed_seconds = game->started_at == 0
        ? 0.0
        : difftime(now, game->started_at);
    if (elapsed_seconds < 0.0) {
        elapsed_seconds = 0.0;
    }
    const unsigned long elapsed = (unsigned long)elapsed_seconds;
    APPEND(string_buffer_append_format(
        output,
        "<section class=\"hud\"><div><small>PHASE</small><strong>%s</strong></div>"
        "<div><small>TURN</small><strong>%s</strong></div>"
        "<div><small>ELAPSED</small><strong>%02lu:%02lu</strong></div>"
        "<div><small>SEED</small><strong>%u</strong></div>"
        "<div><small>THREAT</small><strong>%s</strong></div>"
        "<div><small>FRIENDLY FLEET</small><strong>%u / 5</strong></div>"
        "<div><small>HOSTILE FLEET</small><strong>%u / 5</strong></div>"
        "<div class=\"shot-counter\"><small>PLAYER SHOTS</small>"
        "<strong>%u</strong><span class=\"shells\">",
        in_combat ? "COMBAT" : "MISSION COMPLETE",
        game->current_turn == GAME_TURN_PLAYER ? "PLAYER" : "COMPUTER",
        elapsed / 60,
        elapsed % 60,
        game->actual_seed,
        difficulty_name(game->difficulty),
        board_count_remaining_ships(game->player_ships),
        board_count_remaining_ships(game->computer_ships),
        game->player_shots_fired
    ));
    for (unsigned int shell = 0; shell < 10; ++shell) {
        APPEND(string_buffer_append(
            output,
            shell < game->player_shots_fired
                ? "<i class=\"shell spent\"></i>"
                : "<i class=\"shell\"></i>"
        ));
    }
    APPEND(string_buffer_append(
        output,
        "</span></div><div><small>COMPUTER SHOTS</small><strong>"
    ));
    APPEND(string_buffer_append_format(
        output, "%u</strong></div></section>",
        game->computer_shots_fired
    ));

    APPEND(string_buffer_append(
        output,
        "<section class=\"boards\"><article class=\"panel board-panel\">"
        "<div class=\"panel-heading\"><span>FRIENDLY TERRITORY</span>"
        "<span>DEFENSIVE GRID</span></div>"
    ));
    APPEND(append_friendly_board(output, &game->player_board));
    APPEND(string_buffer_append(output, "</article>"));
    APPEND(string_buffer_append(
        output,
        "<article class=\"panel board-panel\"><div class=\"panel-heading\">"
        "<span>HOSTILE TERRITORY</span><span>SELECT A CELL TO FIRE</span></div>"
    ));
    APPEND(append_hostile_board(output, game));
    APPEND(string_buffer_append(output, "</article></section>"));

    if (game->phase == GAME_PHASE_FINISHED) {
        APPEND(string_buffer_append(
            output,
            "<section class=\"panel outcome\"><h2>MISSION "
        ));
        APPEND(string_buffer_append(
            output,
            game->result == GAME_RESULT_PLAYER_WIN
                ? "SUCCESS"
                : "FAILED"
        ));
        APPEND(string_buffer_append(
            output,
            "</h2><form method=\"post\" action=\"/restart\">"
            "<button class=\"action-button\" type=\"submit\">"
            "NEW DEPLOYMENT</button></form></section>"
        ));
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
        "font-size:12px;margin:-12px 0 0}.selected-difficulty{color:var(--orange)}"
        ".difficulty-scale{display:grid;grid-template-columns:repeat(5,1fr);"
        "gap:8px;color:var(--muted);font-size:9px}.action-button{background:"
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

    return string_buffer_append(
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
    );
}
