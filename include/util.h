#ifndef UTIL_H
#define UTIL_H

#include "battleship.h"

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} StringBuffer;

void string_buffer_initialize(StringBuffer *buffer);
void string_buffer_destroy(StringBuffer *buffer);
bool string_buffer_append_n(StringBuffer *buffer, const char *text, size_t length);
bool string_buffer_append(StringBuffer *buffer, const char *text);
bool string_buffer_append_format(StringBuffer *buffer, const char *format, ...);
bool string_buffer_append_html_escaped(StringBuffer *buffer, const char *text);
bool util_parse_unsigned(const char *text, unsigned int *value);
bool util_url_decode(const char *encoded, char *decoded, size_t capacity);
void util_seed_random(unsigned int seed);
bool util_random_bounded(unsigned int exclusive_upper_bound, unsigned int *value);

#endif
