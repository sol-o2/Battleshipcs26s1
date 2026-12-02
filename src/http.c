#include "http.h"

#include "board.h"
#include "game.h"
#include "render.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static const char *find_header_terminator(const char *data, size_t length)
{
    if (length < 4) {
        return NULL;
    }
    for (size_t index = 0; index <= length - 4; ++index) {
        if (memcmp(data + index, "\r\n\r\n", 4) == 0) {
            return data + index;
        }
    }
    return NULL;
}

static bool header_name_equals(
    const char *header,
    size_t header_length,
    const char *name
)
{
    const size_t name_length = strlen(name);
    if (header_length != name_length) {
        return false;
    }
    for (size_t index = 0; index < name_length; ++index) {
        if (tolower((unsigned char)header[index]) !=
            tolower((unsigned char)name[index])) {
            return false;
        }
    }
    return true;
}

static bool parse_decimal_size(
    const char *value,
    size_t length,
    size_t *parsed_value
)
{
    if (length == 0 || parsed_value == NULL) {
        return false;
    }

    size_t result = 0;
    for (size_t index = 0; index < length; ++index) {
        if (value[index] < '0' || value[index] > '9') {
            return false;
        }
        const size_t digit = (size_t)(value[index] - '0');
        if (result > (SIZE_MAX - digit) / 10) {
            return false;
        }
        result = result * 10 + digit;
    }
    *parsed_value = result;
    return true;
}

HttpParseResult http_parse_request(
    const char *data,
    size_t data_length,
    HttpRequest *request,
    size_t *required_length
)
{
    if (data == NULL || request == NULL || required_length == NULL) {
        return HTTP_PARSE_BAD_REQUEST;
    }
    *required_length = 0;
    request->is_async = false;

    const char *header_end = find_header_terminator(data, data_length);
    if (header_end == NULL) {
        return data_length > HTTP_MAX_REQUEST_BYTES
            ? HTTP_PARSE_TOO_LARGE
            : HTTP_PARSE_INCOMPLETE;
    }

    const size_t header_length = (size_t)(header_end - data);
    if (header_length + 4 > HTTP_MAX_REQUEST_BYTES) {
        return HTTP_PARSE_TOO_LARGE;
    }
    if (memchr(data, '\0', header_length + 4) != NULL) {
        return HTTP_PARSE_BAD_REQUEST;
    }

    const char *request_line_end = NULL;
    for (size_t index = 0; index + 1 < header_length; ++index) {
        if (data[index] == '\r' && data[index + 1] == '\n') {
            request_line_end = data + index;
            break;
        }
    }
    if (request_line_end == NULL) {
        return HTTP_PARSE_BAD_REQUEST;
    }

    const char *first_space = memchr(data, ' ', (size_t)(request_line_end - data));
    if (first_space == NULL || first_space == data) {
        return HTTP_PARSE_BAD_REQUEST;
    }
    const char *path_start = first_space + 1;
    const char *second_space = memchr(
        path_start, ' ', (size_t)(request_line_end - path_start)
    );
    if (second_space == NULL || second_space == path_start ||
        (size_t)(first_space - data) >= sizeof(request->method) ||
        (size_t)(second_space - path_start) >= sizeof(request->path)) {
        return HTTP_PARSE_BAD_REQUEST;
    }

    const size_t version_length =
        (size_t)(request_line_end - second_space - 1);
    const char *version = second_space + 1;
    if ((version_length != 8 || memcmp(version, "HTTP/1.1", 8) != 0) &&
        (version_length != 8 || memcmp(version, "HTTP/1.0", 8) != 0)) {
        return HTTP_PARSE_BAD_REQUEST;
    }

    memcpy(request->method, data, (size_t)(first_space - data));
    request->method[first_space - data] = '\0';
    const char *query_start = memchr(
        path_start, '?', (size_t)(second_space - path_start)
    );
    const size_t path_length = query_start != NULL
        ? (size_t)(query_start - path_start)
        : (size_t)(second_space - path_start);
    if (path_length == 0 || path_start[0] != '/' ||
        path_length >= sizeof(request->path)) {
        return HTTP_PARSE_BAD_REQUEST;
    }
    memcpy(request->path, path_start, path_length);
    request->path[path_length] = '\0';

    size_t content_length = 0;
    bool has_content_length = false;
    bool has_requested_with = false;
    const char *header_line = request_line_end + 2;
    while (header_line < header_end) {
        const char *line_end = NULL;
        for (const char *cursor = header_line; cursor <= header_end; ++cursor) {
            if (cursor[0] == '\r' && cursor[1] == '\n') {
                line_end = cursor;
                break;
            }
        }
        if (line_end == NULL) {
            return HTTP_PARSE_BAD_REQUEST;
        }
        const char *colon = memchr(
            header_line, ':', (size_t)(line_end - header_line)
        );
        if (colon == NULL || colon == header_line) {
            return HTTP_PARSE_BAD_REQUEST;
        }
        const char *value_start = colon + 1;
        while (value_start < line_end && (*value_start == ' ' || *value_start == '\t')) {
            ++value_start;
        }
        const char *value_end = line_end;
        while (value_end > value_start &&
               (value_end[-1] == ' ' || value_end[-1] == '\t')) {
            --value_end;
        }
        if (header_name_equals(
                header_line,
                (size_t)(colon - header_line),
                "Content-Length"
            )) {
            if (has_content_length ||
                !parse_decimal_size(
                    value_start,
                    (size_t)(value_end - value_start),
                    &content_length
                )) {
                return HTTP_PARSE_BAD_REQUEST;
            }
            has_content_length = true;
        } else if (header_name_equals(
                       header_line,
                       (size_t)(colon - header_line),
                       "X-Requested-With"
                   )) {
            static const char async_header_value[] = "Battleship-Async";
            if (has_requested_with) {
                return HTTP_PARSE_BAD_REQUEST;
            }
            has_requested_with = true;
            request->is_async =
                (size_t)(value_end - value_start) ==
                    sizeof(async_header_value) - 1 &&
                memcmp(
                    value_start,
                    async_header_value,
                    sizeof(async_header_value) - 1
                ) == 0;
        } else if (header_name_equals(
                       header_line,
                       (size_t)(colon - header_line),
                       "Transfer-Encoding"
                   )) {
            return HTTP_PARSE_BAD_REQUEST;
        }
        header_line = line_end + 2;
    }

    if (content_length > HTTP_MAX_BODY_BYTES ||
        header_length + 4 > HTTP_MAX_REQUEST_BYTES - content_length) {
        return HTTP_PARSE_TOO_LARGE;
    }
    *required_length = header_length + 4 + content_length;
    if (data_length < *required_length) {
        return HTTP_PARSE_INCOMPLETE;
    }
    if (memchr(header_end + 4, '\0', content_length) != NULL) {
        return HTTP_PARSE_BAD_REQUEST;
    }

    request->body_length = content_length;
    memcpy(request->body, header_end + 4, content_length);
    request->body[content_length] = '\0';
    return HTTP_PARSE_COMPLETE;
}

bool http_get_form_value(
    const HttpRequest *request,
    const char *key,
    char *value,
    size_t value_capacity
)
{
    if (request == NULL || key == NULL || value == NULL ||
        value_capacity == 0 || request->body_length > HTTP_MAX_BODY_BYTES) {
        return false;
    }

    const char *cursor = request->body;
    const char *body_end = request->body + request->body_length;
    bool found = false;
    while (cursor < body_end) {
        const char *pair_end = memchr(cursor, '&', (size_t)(body_end - cursor));
        if (pair_end == NULL) {
            pair_end = body_end;
        }
        const char *equals = memchr(cursor, '=', (size_t)(pair_end - cursor));
        const char *key_end = equals == NULL ? pair_end : equals;
        const char *encoded_value = equals == NULL ? pair_end : equals + 1;

        const size_t encoded_key_length = (size_t)(key_end - cursor);
        const size_t encoded_value_length =
            (size_t)(pair_end - encoded_value);
        if (encoded_key_length >= 256 ||
            encoded_value_length > HTTP_MAX_BODY_BYTES) {
            return false;
        }
        char encoded_key[256];
        char decoded_key[256];
        char encoded_value_copy[HTTP_MAX_BODY_BYTES + 1];
        char decoded_value[HTTP_MAX_BODY_BYTES + 1];
        memcpy(encoded_key, cursor, encoded_key_length);
        encoded_key[encoded_key_length] = '\0';
        memcpy(encoded_value_copy, encoded_value, encoded_value_length);
        encoded_value_copy[encoded_value_length] = '\0';
        if (!util_url_decode(encoded_key, decoded_key, sizeof(decoded_key)) ||
            !util_url_decode(
                encoded_value_copy,
                decoded_value,
                sizeof(decoded_value)
            )) {
            return false;
        }

        if (strcmp(decoded_key, key) == 0) {
            if (found || strlen(decoded_value) >= value_capacity) {
                return false;
            }
            memcpy(value, decoded_value, strlen(decoded_value) + 1);
            found = true;
        }

        cursor = pair_end < body_end ? pair_end + 1 : body_end;
    }
    return found;
}

static bool append_http_response(
    StringBuffer *response,
    unsigned int status,
    const char *reason,
    const char *content_type,
    const char *location,
    const StringBuffer *body
)
{
    if (response == NULL || reason == NULL || content_type == NULL ||
        body == NULL) {
        return false;
    }

    if (!string_buffer_append_format(
            response,
            "HTTP/1.1 %u %s\r\n"
            "Content-Type: %s\r\n"
            "Content-Length: %zu\r\n"
            "Connection: close\r\n"
            "X-Content-Type-Options: nosniff\r\n"
            "Cache-Control: no-store\r\n",
            status,
            reason,
            content_type,
            body->length
        )) {
        return false;
    }
    if (location != NULL &&
        !string_buffer_append_format(response, "Location: %s\r\n", location)) {
        return false;
    }
    if (!string_buffer_append(response, "\r\n")) {
        return false;
    }
    return string_buffer_append_n(response, body->data, body->length);
}

static bool send_text_response(
    StringBuffer *response,
    unsigned int status,
    const char *reason,
    const char *text
)
{
    StringBuffer body;
    string_buffer_initialize(&body);
    const bool body_ok = string_buffer_append(&body, text);
    const bool response_ok = body_ok && append_http_response(
        response,
        status,
        reason,
        "text/plain; charset=utf-8",
        NULL,
        &body
    );
    string_buffer_destroy(&body);
    return response_ok;
}

static bool send_redirect(StringBuffer *response, const char *location)
{
    StringBuffer empty_body;
    string_buffer_initialize(&empty_body);
    const bool result = append_http_response(
        response, 303, "See Other", "text/html; charset=utf-8",
        location, &empty_body
    );
    string_buffer_destroy(&empty_body);
    return result;
}

static bool send_rendered_page(
    StringBuffer *response,
    unsigned int status,
    const char *reason,
    const char *location,
    StringBuffer *page
)
{
    const bool result = append_http_response(
        response,
        status,
        reason,
        "text/html; charset=utf-8",
        location,
        page
    );
    string_buffer_destroy(page);
    return result;
}

static bool send_deployment_page(
    const GameState *game,
    const char *notice,
    unsigned int status,
    const char *reason,
    StringBuffer *response
)
{
    StringBuffer page;
    string_buffer_initialize(&page);
    if (!render_deployment_page(game, notice, &page)) {
        string_buffer_destroy(&page);
        return false;
    }
    return send_rendered_page(response, status, reason, NULL, &page);
}

static bool send_placement_page(
    const GameState *game,
    const char *notice,
    unsigned int status,
    const char *reason,
    StringBuffer *response
)
{
    StringBuffer page;
    string_buffer_initialize(&page);
    if (!render_placement_page(game, notice, &page)) {
        string_buffer_destroy(&page);
        return false;
    }
    return send_rendered_page(response, status, reason, NULL, &page);
}

static bool send_combat_page(
    const GameState *game,
    const char *notice,
    unsigned int status,
    const char *reason,
    StringBuffer *response
)
{
    StringBuffer page;
    string_buffer_initialize(&page);
    if (!render_combat_page(game, notice, &page)) {
        string_buffer_destroy(&page);
        return false;
    }
    return send_rendered_page(response, status, reason, NULL, &page);
}

static bool read_unsigned_field(
    const HttpRequest *request,
    const char *field_name,
    unsigned int maximum,
    unsigned int *value
)
{
    char text[32];
    unsigned int parsed;
    if (!http_get_form_value(request, field_name, text, sizeof(text)) ||
        !util_parse_unsigned(text, &parsed) ||
        parsed > maximum) {
        return false;
    }
    *value = parsed;
    return true;
}

static const char *placement_error_message(GameActionResult result)
{
    switch (result) {
        case GAME_ACTION_INVALID_ARGUMENT:
        case GAME_ACTION_INVALID_PHASE:
            return "The deployment request is not valid for the current phase.";
        case GAME_ACTION_INVALID_SHIP_ID:
            return "Select a valid ship that has not already been deployed.";
        case GAME_ACTION_INVALID_DIRECTION:
            return "Select a valid ship heading.";
        case GAME_ACTION_OUT_OF_BOUNDS:
            return "That placement extends beyond the board.";
        case GAME_ACTION_OVERLAP:
            return "That placement overlaps another ship.";
        case GAME_ACTION_SHIP_ALREADY_PLACED:
            return "That ship has already been deployed.";
        case GAME_ACTION_OK:
            return "";
        case GAME_ACTION_INVALID_DIFFICULTY:
        case GAME_ACTION_ALREADY_TARGETED:
        case GAME_ACTION_INTERNAL_ERROR:
            return "The deployment could not be completed.";
    }
    return "The deployment could not be completed.";
}

static bool handle_start(
    GameState *game,
    const HttpRequest *request,
    StringBuffer *response
)
{
    unsigned int seed;
    unsigned int difficulty;
    if (!read_unsigned_field(
            request, "seed", UINT_MAX, &seed
        ) ||
        !read_unsigned_field(
            request, "difficulty", DIFFICULTY_TITAN_PROTOCOL, &difficulty
        ) ||
        difficulty < DIFFICULTY_TRAINING_SIM) {
        return send_deployment_page(
            game,
            "Enter a valid unsigned seed and select a difficulty from 1 to 5.",
            400,
            "Bad Request",
            response
        );
    }

    const GameActionResult result = game_start(
        game, (Difficulty)difficulty, seed
    );
    if (result != GAME_ACTION_OK) {
        return send_deployment_page(
            game,
            result == GAME_ACTION_INVALID_DIFFICULTY
                ? "Select a difficulty from 1 to 5."
                : "The game could not be initialized.",
            400,
            "Bad Request",
            response
        );
    }
    return request->is_async
        ? send_placement_page(game, NULL, 200, "OK", response)
        : send_redirect(response, "/place");
}

static bool handle_place(
    GameState *game,
    const HttpRequest *request,
    StringBuffer *response
)
{
    unsigned int ship_id;
    unsigned int row;
    unsigned int column;
    unsigned int direction;
    if (!read_unsigned_field(request, "ship_id", SHIP_COUNT, &ship_id) ||
        ship_id == 0 ||
        !read_unsigned_field(request, "row", BOARD_ROWS - 1, &row) ||
        !read_unsigned_field(request, "column", BOARD_COLUMNS - 1, &column) ||
        !read_unsigned_field(request, "direction", SHIP_DIRECTION_EAST, &direction)) {
        return send_placement_page(
            game,
            "Enter a valid ship, board coordinate, and direction.",
            400,
            "Bad Request",
            response
        );
    }

    const GameActionResult result = game_place_player_ship(
        game,
        (uint8_t)ship_id,
        (int)row,
        (int)column,
        (ShipDirection)direction
    );
    if (result != GAME_ACTION_OK) {
        const char *message = placement_error_message(result);
        if (game->phase == GAME_PHASE_PLACEMENT) {
            return send_placement_page(
                game, message, 400, "Bad Request", response
            );
        }
        return send_combat_page(
            game, message, 400, "Bad Request", response
        );
    }

    if (request->is_async) {
        return game->phase == GAME_PHASE_COMBAT
            ? send_combat_page(game, NULL, 200, "OK", response)
            : send_placement_page(game, NULL, 200, "OK", response);
    }
    return send_redirect(
        response,
        game->phase == GAME_PHASE_COMBAT ? "/game" : "/place"
    );
}

static bool handle_fire(
    GameState *game,
    const HttpRequest *request,
    StringBuffer *response
)
{
    unsigned int row;
    unsigned int column;
    if (!read_unsigned_field(request, "row", BOARD_ROWS - 1, &row) ||
        !read_unsigned_field(request, "column", BOARD_COLUMNS - 1, &column)) {
        return send_combat_page(
            game,
            "Enter a valid target coordinate.",
            400,
            "Bad Request",
            response
        );
    }

    const GameActionResult result = game_fire_player(
        game, (int)row, (int)column
    );
    if (result != GAME_ACTION_OK) {
        const char *message = result == GAME_ACTION_ALREADY_TARGETED
            ? "That coordinate has already been targeted."
            : result == GAME_ACTION_INVALID_PHASE
                ? "The game is not accepting shots right now."
                : "The target coordinate is not valid.";
        return send_combat_page(
            game, message, 400, "Bad Request", response
        );
    }
    return request->is_async
        ? send_combat_page(game, NULL, 200, "OK", response)
        : send_redirect(response, "/game");
}

static bool method_is(const HttpRequest *request, const char *method)
{
    return strcmp(request->method, method) == 0;
}

static bool method_not_allowed(StringBuffer *response)
{
    return send_text_response(
        response,
        405,
        "Method Not Allowed",
        "Method not allowed for this endpoint."
    );
}

bool http_handle_request(
    GameState *game,
    const HttpRequest *request,
    StringBuffer *response
)
{
    if (game == NULL || request == NULL || response == NULL) {
        return false;
    }

    if (strcmp(request->path, "/style.css") == 0) {
        if (!method_is(request, "GET")) {
            return method_not_allowed(response);
        }
        StringBuffer css;
        string_buffer_initialize(&css);
        if (!render_stylesheet(&css)) {
            string_buffer_destroy(&css);
            return false;
        }
        const bool sent = append_http_response(
            response,
            200,
            "OK",
            "text/css; charset=utf-8",
            NULL,
            &css
        );
        string_buffer_destroy(&css);
        return sent;
    }
    if (strcmp(request->path, "/app.js") == 0) {
        if (!method_is(request, "GET")) {
            return method_not_allowed(response);
        }
        StringBuffer script;
        string_buffer_initialize(&script);
        if (!render_interaction_script(&script)) {
            string_buffer_destroy(&script);
            return false;
        }
        const bool sent = append_http_response(
            response,
            200,
            "OK",
            "text/javascript; charset=utf-8",
            NULL,
            &script
        );
        string_buffer_destroy(&script);
        return sent;
    }

    if (strcmp(request->path, "/") == 0) {
        return method_is(request, "GET")
            ? send_deployment_page(game, NULL, 200, "OK", response)
            : method_not_allowed(response);
    }
    if (strcmp(request->path, "/start") == 0) {
        return method_is(request, "POST")
            ? handle_start(game, request, response)
            : method_not_allowed(response);
    }
    if (strcmp(request->path, "/place") == 0) {
        if (method_is(request, "POST")) {
            return handle_place(game, request, response);
        }
        if (!method_is(request, "GET")) {
            return method_not_allowed(response);
        }
        if (game->phase == GAME_PHASE_PLACEMENT) {
            return send_placement_page(game, NULL, 200, "OK", response);
        }
        if (game->phase == GAME_PHASE_COMBAT ||
            game->phase == GAME_PHASE_FINISHED) {
            return send_redirect(response, "/game");
        }
        return send_redirect(response, "/");
    }
    if (strcmp(request->path, "/game") == 0) {
        if (!method_is(request, "GET")) {
            return method_not_allowed(response);
        }
        if (game->phase == GAME_PHASE_PLACEMENT) {
            return send_redirect(response, "/place");
        }
        if (game->phase == GAME_PHASE_COMBAT ||
            game->phase == GAME_PHASE_FINISHED) {
            return send_combat_page(game, NULL, 200, "OK", response);
        }
        return send_redirect(response, "/");
    }
    if (strcmp(request->path, "/fire") == 0) {
        return method_is(request, "POST")
            ? handle_fire(game, request, response)
            : method_not_allowed(response);
    }
    if (strcmp(request->path, "/restart") == 0) {
        if (!method_is(request, "POST")) {
            return method_not_allowed(response);
        }
        game_initialize(game);
        return request->is_async
            ? send_deployment_page(game, NULL, 200, "OK", response)
            : send_redirect(response, "/");
    }

    return send_text_response(
        response,
        404,
        "Not Found",
        "The requested endpoint does not exist."
    );
}
