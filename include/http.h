#ifndef HTTP_H
#define HTTP_H

#include "battleship.h"
#include "util.h"

#define HTTP_MAX_REQUEST_BYTES 8192
#define HTTP_MAX_BODY_BYTES 4096

typedef struct {
    char method[8];
    char path[256];
    char body[HTTP_MAX_BODY_BYTES + 1];
    size_t body_length;
    bool is_async;
} HttpRequest;

typedef enum {
    HTTP_PARSE_COMPLETE = 0,
    HTTP_PARSE_INCOMPLETE,
    HTTP_PARSE_BAD_REQUEST,
    HTTP_PARSE_TOO_LARGE
} HttpParseResult;

HttpParseResult http_parse_request(
    const char *data,
    size_t data_length,
    HttpRequest *request,
    size_t *required_length
);
bool http_get_form_value(
    const HttpRequest *request,
    const char *key,
    char *value,
    size_t value_capacity
);
bool http_handle_request(
    GameState *game,
    const HttpRequest *request,
    StringBuffer *response
);

#endif
