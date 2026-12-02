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
        "</title><link rel=\"stylesheet\" href=\"/style.css\">"
    ));
    APPEND(string_buffer_append(
        output,
        "<script src=\"/app.js\" defer></script></head><body>"
        "<main class=\"page-shell\" data-page-path=\""
    ));
    APPEND(string_buffer_append_html_escaped(output, page_path));
    APPEND(string_buffer_append(output, "\">"));
    return true;
}

static bool append_document_end(StringBuffer *output)
{
    return string_buffer_append(
        output,
        "</main><footer>FRONTIER DEFENSE GRID // PILOT SIMULATION</footer>"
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
        "<label class=\"ship-select\">Ship <select name=\"ship_id\" "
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
        "<label class=\"coordinate-select\">%s <select name=\"%s\" "
        "id=\"%s-select\" required>",
        name,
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
        "<div class=\"board-wrap\"><table class=\"board placement-board\" "
        "data-placement-board aria-label=\"Your ship placement board\">"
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
            output, "<tr><th>%d</th>", row + 1
        ));
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            const Cell *cell = &board->cells[row][column];
            if (cell->ship_id == 0) {
                APPEND(string_buffer_append_format(
                    output,
                    "<td class=\"water\"><button type=\"button\" "
                    "class=\"placement-cell\" data-row=\"%d\" "
                    "data-column=\"%d\" aria-label=\"Place ship at row %d, "
                    "column %c\">+</button></td>",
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
                    "data-column=\"%d\" aria-label=\"Ship %s at row %d, "
                    "column %c; choose to attempt a placement here\">%u</button></td>",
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
                    "<td class=\"shot-hit outgoing-hit\" title=\"Player hit\">"
                    "<span class=\"shot-marker\" aria-label=\"Player hit\">X"
                    "</span></td>"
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
    APPEND(append_document_start(
        output, "Battleship // Deployment", "/"
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"hero\"><p class=\"eyebrow\">FRONTIER OPS / "
        "PILOT LINK</p><h1>HOLD THE <em>LINE</em></h1>"
        "<p class=\"lede\">Configure your defense simulation and prepare "
        "to deploy the fleet.</p></section><section class=\"panel config-panel\">"
        "<div class=\"panel-heading\"><span>01 / DROP CONFIGURATION</span>"
        "<span class=\"panel-code\">PILOT LINK // READY</span></div>"
    ));
    APPEND(append_notice(output, notice, NULL));
    APPEND(string_buffer_append(
        output,
        "<form method=\"post\" action=\"/start\" class=\"config-form\">"
        "<label>Random seed <input type=\"number\" name=\"seed\" min=\"0\" "
        "max=\"4294967295\" value=\"0\" required></label>"
        "<p class=\"field-help\">Seed 0 selects a seed from system time. "
        "Any other unsigned integer is used directly.</p>"
        "<label class=\"difficulty-field\">Threat profile "
        "<span class=\"difficulty-readout\"><span class=\"difficulty-index\">"
    ));
    APPEND(string_buffer_append_format(output, "%d", (int)difficulty));
    APPEND(string_buffer_append(
        output,
        "</span><output class=\"selected-difficulty\" data-difficulty-name>"
    ));
    APPEND(string_buffer_append_html_escaped(
        output, difficulty_name(difficulty)
    ));
    APPEND(string_buffer_append(
        output,
        "</output></span><input type=\"range\" id=\"difficulty-select\" "
        "name=\"difficulty\" min=\"1\" max=\"5\" "
        "value=\""
    ));
    APPEND(string_buffer_append_format(output, "%d", (int)difficulty));
    APPEND(string_buffer_append(
        output,
        "\" class=\"difficulty-slider\" required></label><div class=\"difficulty-scale\">"
        "<span data-difficulty-step=\"1\">01 / TRAINING SIM</span>"
        "<span data-difficulty-step=\"2\">02 / CERTIFIED GRUNT</span>"
        "<span data-difficulty-step=\"3\">03 / PILOT</span>"
        "<span data-difficulty-step=\"4\">04 / PREDATOR</span>"
        "<span data-difficulty-step=\"5\">05 / TITAN PROTOCOL</span></div>"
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
    APPEND(append_document_start(
        output, "Battleship // Fleet Placement", "/place"
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"page-heading\"><p class=\"eyebrow\">02 / "
        "FLEET PLACEMENT</p><h1>DEPLOY YOUR <em>VESSELS</em></h1>"
        "<p>Drag a ship onto a cell or select it and click a cell. "
        "Use arrow keys or W/A/S/D to set its heading.</p></section>"
    ));
    APPEND(append_notice(output, notice, game->last_message));
    APPEND(string_buffer_append(
        output,
        "<div class=\"placement-layout\">"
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
        "<div class=\"fleet-list\"><h2>Ships remaining</h2>"
    ));
    APPEND(string_buffer_append(
        output,
        "</ul><div class=\"fleet-cards\">"
    ));
    for (uint8_t ship_id = 1; ship_id <= SHIP_COUNT; ++ship_id) {
        if (!board_contains_ship(&game->player_board, ship_id)) {
            APPEND(string_buffer_append_format(
                output,
                "<button type=\"button\" class=\"fleet-ship-card\" "
                "draggable=\"true\" data-ship-card data-ship-id=\"%u\" "
                "data-ship-length=\"%u\" aria-pressed=\"false\">"
                "<span class=\"ship-card-id\">%02u</span><span class=\""
                "ship-card-name\">%s</span><small>%u SECTIONS</small></button>",
                (unsigned int)ship_id,
                (unsigned int)board_get_ship_length(ship_id),
                (unsigned int)ship_id,
                board_get_ship_name(ship_id),
                (unsigned int)board_get_ship_length(ship_id)
            ));
        }
    }
    APPEND(string_buffer_append(
        output,
        "</div><p class=\"placement-hint\">Select or drag a ship, then drop "
        "it on the board. Arrow keys / W A S D change heading.</p></div>"
        "<form method=\"post\" action=\"/place\" id=\"placement-form\" "
        "class=\"placement-form\">"
    ));
    APPEND(append_ship_select(output, &game->player_board));
    APPEND(append_coordinate_select(output, "row"));
    APPEND(append_coordinate_select(output, "column"));
    APPEND(string_buffer_append(
        output,
        "<label class=\"direction-select\">Heading <select name=\"direction\" "
        "id=\"direction-select\" required>"
        "<option value=\"0\">North</option><option value=\"1\">South</option>"
        "<option value=\"2\">West</option><option value=\"3\">East</option>"
        "</select></label><fieldset class=\"heading-controls\">"
        "<legend>Heading controls <span data-heading-label>North</span></legend>"
        "<button type=\"button\" data-heading=\"0\" aria-label=\"Face north "
        "(up arrow or W)\">↑ <small>W</small></button>"
        "<button type=\"button\" data-heading=\"2\" aria-label=\"Face west "
        "(left arrow or A)\">← <small>A</small></button>"
        "<button type=\"button\" data-heading=\"3\" aria-label=\"Face east "
        "(right arrow or D)\">→ <small>D</small></button>"
        "<button type=\"button\" data-heading=\"1\" aria-label=\"Face south "
        "(down arrow or S)\">↓ <small>S</small></button>"
        "</fieldset><button class=\"action-button\" type=\"submit\">"
        "CONFIRM PLACEMENT <span>&gt;</span></button></form></section>"
    ));
    APPEND(string_buffer_append(output, "</div>"));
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
        output, "Battleship // Combat", "/game"
    ));
    APPEND(string_buffer_append(
        output,
        "<section class=\"page-heading\"><p class=\"eyebrow\">03 / FRONTIER "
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
        "<div><small>ELAPSED</small><strong data-game-started-at=\"%lld\" "
        "data-timer-active=\"%s\">%02lu:%02lu</strong></div>"
        "<div><small>SEED</small><strong>%u</strong></div>"
        "<div><small>THREAT</small><strong>%s</strong></div>"
        "<div><small>FRIENDLY FLEET</small><strong>%u / 5</strong></div>"
        "<div><small>HOSTILE FLEET</small><strong>%u / 5</strong></div>"
        "<div class=\"shot-counter\"><small>PLAYER SHOTS</small>"
        "<strong>%u</strong><span class=\"shells\">",
        in_combat ? "COMBAT" : "MISSION COMPLETE",
        game->current_turn == GAME_TURN_PLAYER ? "PLAYER" : "COMPUTER",
        (long long)game->started_at,
        in_combat && game->started_at != 0 ? "true" : "false",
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
    APPEND(string_buffer_append(
        output,
        "<div class=\"shot-legend\"><span><i class=\"legend-hit\">X</i> "
        "HIT / IMPACT</span><span><i class=\"legend-miss\">O</i> "
        "MISS / SPLASH</span></div>"
    ));
    APPEND(append_friendly_board(output, &game->player_board));
    APPEND(string_buffer_append(output, "</article>"));
    APPEND(string_buffer_append(
        output,
        "<article class=\"panel board-panel\"><div class=\"panel-heading\">"
        "<span>HOSTILE TERRITORY</span><span>SELECT A CELL TO FIRE</span></div>"
    ));
    APPEND(string_buffer_append(
        output,
        "<div class=\"shot-legend\"><span><i class=\"legend-hit\">X</i> "
        "PLAYER HIT</span><span><i class=\"legend-miss\">O</i> "
        "PLAYER MISS</span></div>"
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

bool render_interaction_script(StringBuffer *output)
{
    if (output == NULL) {
        return false;
    }

    APPEND(string_buffer_append(
        output,
        "(()=>{const main=document.querySelector('.page-shell');if(!main)return;"
        "function setActionStatus(message,state){let status=main.querySelector("
        "'[data-action-status]');if(!status){status=document.createElement('p');"
        "status.className='notice action-status';status.dataset.actionStatus='true';"
        "status.setAttribute('role','status');const heading=main.querySelector("
        "'.hero,.page-heading');if(heading)heading.insertAdjacentElement('afterend',status);"
        "else main.prepend(status)}status.dataset.state=state;status.textContent=message}"
        "async function submitForm(form){const body=new URLSearchParams(new FormData(form));"
        "main.setAttribute('aria-busy','true');main.querySelectorAll('button,input,select')"
        ".forEach(control=>control.disabled=true);"
        "setActionStatus('UPLINK ACTIVE / TRANSMITTING ORDER...','pending');"
        "try{const response=await fetch(form.action,{method:'POST',"
        "headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8',"
        "'X-Requested-With':'Battleship-Async'},body,cache:'no-store',"
        "credentials:'same-origin'});const contentType=response.headers.get('content-type')||'';"
        "const html=await response.text();if(!contentType.toLowerCase().includes('text/html'))"
        "throw new Error(`Server returned HTTP ${response.status}: ${html||'unexpected response'}`);"
        "const nextDocument=new DOMParser().parseFromString(html,'text/html');"
        "const nextMain=nextDocument.querySelector('.page-shell');"
        "if(!nextMain)throw new Error('The server response did not contain the game screen.');"
        "document.title=nextDocument.title;const nextPath=nextMain.dataset.pagePath;"
        "if(nextPath){main.dataset.pagePath=nextPath;"
        "if(location.pathname!==nextPath)history.replaceState(null,'',nextPath)}"
        "main.innerHTML=nextMain.innerHTML;"
        "main.removeAttribute('aria-busy');initializePage();"
        "const heading=main.querySelector('.hero h1,.page-heading h1');"
        "if(heading){heading.tabIndex=-1;heading.focus({preventScroll:true})}"
        "if(!response.ok&&!main.querySelector('.notice'))"
        "setActionStatus(`SERVER REJECTED THE ORDER (HTTP ${response.status}).`,'error')"
        "}catch(error){console.error('Async game action failed:',error);"
        "setActionStatus(`UPLINK ERROR / ${error.message}. Your command status is unknown; "
        "inspect the board before retrying.`,'error');"
        "main.removeAttribute('aria-busy');main.querySelectorAll('button,input,select')"
        ".forEach(control=>control.disabled=false)}}"
        "main.addEventListener('submit',event=>{const form=event.target;"
        "if(!(form instanceof HTMLFormElement)||form.method.toUpperCase()!=='POST')return;"
        "event.preventDefault();if(main.getAttribute('aria-busy')==='true')return;"
        "submitForm(form)});"
    ));
    APPEND(string_buffer_append(
        output,
        "function initializePage(){const difficultyInput=document.querySelector("
        "'#difficulty-select');const difficultyOutput=document.querySelector("
        "'[data-difficulty-name]');const difficultyNames=['Training Sim',"
        "'Certified Grunt','Pilot','Predator','Titan Protocol'];"
        "function updateDifficulty(){if(!difficultyInput)return;"
        "const level=Number(difficultyInput.value);"
        "difficultyInput.style.setProperty('--range-progress',`${(level-1)*25}%`);"
        "if(difficultyOutput)difficultyOutput.textContent=difficultyNames[level-1];"
        "document.querySelectorAll('[data-difficulty-step]').forEach(step=>{"
        "const active=Number(step.dataset.difficultyStep)===level;"
        "step.classList.toggle('active',active);"
        "step.setAttribute('aria-current',active?'step':'false')})}"
        "if(difficultyInput){document.documentElement.classList.add('js-enabled');"
        "difficultyInput.addEventListener('input',updateDifficulty);updateDifficulty()}"
        "const form=document.querySelector('#placement-form');"
        "const board=document.querySelector('[data-placement-board]');"
        "if(!form||!board)return;const shipSelect=form.elements.ship_id;"
        "const rowSelect=form.elements.row;const columnSelect=form.elements.column;"
        "const directionSelect=form.elements.direction;"
        "const directionNames=['North','South','West','East'];"
        "const offsets=[[-1,0],[1,0],[0,-1],[0,1]];"
        "document.documentElement.classList.add('js-enabled');"
        "let selectedShip=shipSelect.value;let direction=Number(directionSelect.value);"
        "let origin={row:Number(rowSelect.value),column:Number(columnSelect.value)};"
        "function setShip(id){if(!id||![...shipSelect.options].some(o=>o.value===id))return;"
        "selectedShip=id;shipSelect.value=id;"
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
        "shipSelect.addEventListener('change',()=>setShip(shipSelect.value));"
        "rowSelect.addEventListener('change',()=>{origin.row=Number(rowSelect.value);updatePreview()});"
        "columnSelect.addEventListener('change',()=>{origin.column=Number(columnSelect.value);"
        "updatePreview()});setShip(selectedShip);setDirection(direction)}"
        "initializePage();document.addEventListener('keydown',event=>{"
        "if(event.altKey||event.ctrlKey||event.metaKey||"
        "event.target.matches('input,select,textarea,[contenteditable=true]'))return;"
        "const directionSelect=document.querySelector('#direction-select');"
        "if(!directionSelect)return;const key=event.key.toLowerCase();"
        "const headings={arrowup:0,w:0,arrowdown:1,s:1,arrowleft:2,a:2,arrowright:3,d:3};"
        "if(Object.prototype.hasOwnProperty.call(headings,key)){event.preventDefault();"
        "directionSelect.value=String(headings[key]);"
        "directionSelect.dispatchEvent(new Event('change',{bubbles:true}))}});"
        "setInterval(()=>{const clock=document.querySelector("
        "'[data-timer-active=\"true\"]');if(!clock)return;"
        "const startedAt=Number(clock.dataset.gameStartedAt);"
        "if(!Number.isFinite(startedAt)||startedAt<=0)return;"
        "const elapsed=Math.max(0,Math.floor(Date.now()/1000-startedAt));"
        "clock.textContent=`${String(Math.floor(elapsed/60)).padStart(2,'0')}:"
        "${String(elapsed%60).padStart(2,'0')}`},1000)})();"
    ));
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
        "rgba(255,255,255,.018) 1px,transparent 1px),linear-gradient(90deg,"
        "#ffffff08 1px,transparent 1px);background-size:100% 4px,48px 48px;"
        "font-size:16px;line-height:1.45}.page-shell{width:min(1440px,94vw);"
        "margin:12px auto}.hero{padding:18px 2vw 14px;border-left:3px solid "
        "var(--orange);margin-bottom:12px;position:relative;background:"
        "linear-gradient(105deg,#151b21 0,rgba(21,27,33,.52) 48%,transparent 100%)}"
        ".hero:after{content:'PILOT LINK / STABLE';position:absolute;top:15px;"
        "right:2vw;padding:6px 9px;border:1px solid #684329;color:var(--orange);"
        "background:#151b21;font-size:11px;letter-spacing:.1em}"
        ".eyebrow,.panel-heading,footer{font-size:12px;letter-spacing:.12em;"
        "color:var(--muted)}.hero h1,.page-heading h1{font-size:"
        "clamp(30px,5vw,56px);margin:10px 0;letter-spacing:.04em}.hero em,"
        ".page-heading em{font-style:normal;color:var(--orange)}.lede,.page-heading"
        " p:last-child{color:var(--muted);max-width:740px;font-size:15px;"
        "line-height:1.45}"
        ".panel{background:var(--panel);border:1px solid var(--border);"
        "padding:14px;margin:8px 0;position:relative}.panel:before{content:'';"
        "position:absolute;top:-1px;left:-1px;width:32px;height:3px;"
        "background:var(--orange)}.panel:after{content:'';position:absolute;top:-1px;"
        "right:-1px;width:10px;height:10px;border-top:1px solid var(--orange);"
        "border-right:1px solid var(--orange);pointer-events:none}"
        ".panel-heading{display:flex;justify-content:"
        "space-between;gap:12px;border-bottom:1px solid var(--border);"
        "padding-bottom:8px;margin-bottom:10px}.panel-code{color:var(--orange)}"
        ".config-panel{padding:12px 16px;margin:8px 0}.config-form,.placement-form{"
        "display:grid;gap:14px;max-width:700px}"
        "label{display:grid;gap:7px;color:var(--text);font-size:15px}"
        "input,select{background:#0d1216;color:var(--text);border:1px solid "
        "var(--border);padding:9px;font:inherit;min-width:0}input[type=range]{"
        "accent-color:var(--orange);padding:0}.field-help{color:var(--muted);"
        "font-size:14px;margin:-9px 0 0}.difficulty-readout{display:flex;"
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
        "font-size:11px}.difficulty-scale span{padding:6px 4px;border-left:2px solid "
        "var(--border);transition:color .15s,border-color .15s,background .15s}"
        ".difficulty-scale span.active{color:var(--orange);border-color:var(--orange);"
        "background:linear-gradient(90deg,#f36b2118,transparent);"
        "text-shadow:0 0 10px #f36b2150}.action-button{background:"
        "var(--orange);color:#111;border:0;padding:11px 15px;font-family:inherit;"
        "font-weight:700;font-size:14px;letter-spacing:.08em;text-align:left;"
        "cursor:pointer;width:"
        "fit-content}.action-button span{font-size:18px;margin-left:18px}"
        ".action-button:hover{background:#ff8749}.notice{border-left:3px solid "
        "var(--orange);background:#211b17;padding:10px 14px;line-height:1.45}"
        ".page-heading{margin:10px 0}.page-heading h1{font-size:clamp(28px,4vw,46px)}"
    )) {
        return false;
    }

    if (!string_buffer_append(
        output,
        ".board-wrap{overflow-x:auto}.board{border-collapse:collapse;table-layout:"
        "fixed;margin:0 auto}.board th{width:34px;height:27px;color:var(--muted);"
        "font-size:12px;font-weight:normal}.board td{width:34px;height:34px;"
        "border:1px solid var(--border);background:var(--grid);text-align:center;"
        "padding:0;font-size:14px}.board td span{display:block;line-height:32px}.friendly-ship{"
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
        "background:var(--border);border:1px solid var(--border);margin:8px 0}"
        ".hud>div{background:var(--panel);padding:8px;min-height:52px}.hud small,"
        ".hud strong{display:block}.hud small{color:var(--muted);font-size:11px;"
        "letter-spacing:.08em;margin-bottom:5px}.hud strong{font-size:15px}"
        ".shot-counter strong{font-size:22px;color:var(--orange)}.shells{display:"
        "flex;gap:3px;margin-top:8px}.shell{height:10px;width:4px;background:"
        "var(--border);display:inline-block;border-radius:2px 2px 0 0}.shell.spent{"
        "background:var(--orange)}.boards{display:grid;grid-template-columns:"
        "repeat(2,minmax(0,1fr));gap:8px}.board-panel{min-width:0;padding:10px 6px}"
        ".board-panel .board th{width:clamp(22px,2.4vw,34px)}.board-panel .board td{"
        "width:clamp(22px,2.4vw,34px);height:clamp(22px,2.4vw,34px)}"
        ".board-panel .board td span,.target button{line-height:clamp(20px,2.4vw,32px)}"
        ".outcome{text-align:center}.outcome h2{color:var(--orange)}footer{"
        "text-align:center;padding:14px;border-top:1px solid #222b33}"
        "@media(max-width:850px){.boards{grid-template-columns:1fr}.difficulty-scale{"
        "grid-template-columns:repeat(2,1fr)}}"
        "@media(max-width:520px){.page-shell{width:96vw;margin:12px auto}.panel{padding:"
        "14px 8px}.config-panel{padding:10px}.hero:after{display:none}"
        ".placement-form{grid-template-columns:1fr}"
        ".placement-form label,.placement-form .action-button{grid-column:1}"
        ".board th{width:27px}.board td{width:27px;height:28px}}"
    )) {
        return false;
    }

    if (!string_buffer_append(
        output,
        ".page-shell{margin:12px auto}.page-heading{margin:10px 0}.page-heading p:last-child{"
        "margin:8px 0}.panel{padding:14px;margin:12px 0}.config-panel{padding:12px 16px;"
        "margin:8px 0}.panel-heading{padding-bottom:9px;"
        "margin-bottom:10px}.boards{gap:10px}.board-panel{padding:10px 6px}"
        ".placement-layout{display:grid;grid-template-columns:minmax(360px,1.05fr) "
        "minmax(330px,.95fr);align-items:start;gap:10px}.placement-layout>.panel{margin:0}"
        ".hud{margin:8px 0}.hud>div{padding:7px;min-height:50px}"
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

    return string_buffer_append(
        output,
        ".placement-form .action-button{"
        "padding:10px 13px}.shot-legend{display:flex;gap:13px;flex-wrap:wrap;"
        "padding:0 6px 8px;color:var(--muted);font-size:11px;letter-spacing:.08em}"
        ".action-status[data-state=pending]{border-left-color:#8bd5ee;color:#c4eff8}"
        ".action-status[data-state=error]{border-left-color:#ff604a;color:#ffd1c8}"
        ".page-shell[aria-busy=true]{cursor:progress}"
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
        ".config-panel{padding:10px}.board-panel .board th{width:clamp(23px,7vw,32px)}"
        ".board-panel .board td{width:clamp(23px,7vw,32px);height:clamp(23px,7vw,32px)}"
        ".fleet-ship-card{min-width:calc(50% - 4px);flex:1}.heading-controls{"
        "grid-column:1/-1}.placement-form .action-button{grid-column:1/-1}}"
    );
}
