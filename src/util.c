#include "util.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool string_buffer_reserve(StringBuffer *buffer, size_t additional)
{
    if (buffer == NULL || buffer->length == SIZE_MAX ||
        additional > SIZE_MAX - buffer->length - 1) {
        return false;
    }

    const size_t required = buffer->length + additional + 1;
    if (required <= buffer->capacity) {
        return true;
    }

    size_t capacity = buffer->capacity == 0 ? 128 : buffer->capacity;
    while (capacity < required) {
        if (capacity > SIZE_MAX / 2) {
            capacity = required;
            break;
        }
        capacity *= 2;
    }

    char *resized = realloc(buffer->data, capacity);
    if (resized == NULL) {
        return false;
    }
    buffer->data = resized;
    buffer->capacity = capacity;
    if (buffer->length == 0) {
        buffer->data[0] = '\0';
    }
    return true;
}

void string_buffer_initialize(StringBuffer *buffer)
{
    if (buffer == NULL) {
        return;
    }
    buffer->data = NULL;
    buffer->length = 0;
    buffer->capacity = 0;
}

void string_buffer_destroy(StringBuffer *buffer)
{
    if (buffer == NULL) {
        return;
    }
    free(buffer->data);
    buffer->data = NULL;
    buffer->length = 0;
    buffer->capacity = 0;
}

bool string_buffer_append_n(StringBuffer *buffer, const char *text, size_t length)
{
    if (buffer == NULL || (text == NULL && length != 0) ||
        !string_buffer_reserve(buffer, length)) {
        return false;
    }

    if (length != 0) {
        memcpy(buffer->data + buffer->length, text, length);
        buffer->length += length;
    }
    buffer->data[buffer->length] = '\0';
    return true;
}

bool string_buffer_append(StringBuffer *buffer, const char *text)
{
    return text != NULL &&
           string_buffer_append_n(buffer, text, strlen(text));
}

bool string_buffer_append_format(StringBuffer *buffer, const char *format, ...)
{
    if (buffer == NULL || format == NULL) {
        return false;
    }

    va_list arguments;
    va_start(arguments, format);
    va_list copy;
    va_copy(copy, arguments);
    const int needed = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    if (needed < 0 ||
        !string_buffer_reserve(buffer, (size_t)needed)) {
        va_end(arguments);
        return false;
    }

    const int written = vsnprintf(
        buffer->data + buffer->length,
        buffer->capacity - buffer->length,
        format,
        arguments
    );
    va_end(arguments);
    if (written != needed) {
        return false;
    }
    buffer->length += (size_t)written;
    return true;
}

bool string_buffer_append_html_escaped(StringBuffer *buffer, const char *text)
{
    if (buffer == NULL || text == NULL) {
        return false;
    }

    for (const char *character = text; *character != '\0'; ++character) {
        const char *escaped = NULL;
        switch (*character) {
            case '&':
                escaped = "&amp;";
                break;
            case '<':
                escaped = "&lt;";
                break;
            case '>':
                escaped = "&gt;";
                break;
            case '"':
                escaped = "&quot;";
                break;
            case '\'':
                escaped = "&#39;";
                break;
            default:
                if (!string_buffer_append_n(buffer, character, 1)) {
                    return false;
                }
                continue;
        }
        if (!string_buffer_append(buffer, escaped)) {
            return false;
        }
    }
    return true;
}

bool util_parse_unsigned(const char *text, unsigned int *value)
{
    if (text == NULL || value == NULL || text[0] == '\0') {
        return false;
    }
    for (const char *character = text; *character != '\0'; ++character) {
        if (*character < '0' || *character > '9') {
            return false;
        }
    }

    errno = 0;
    char *end = NULL;
    const unsigned long parsed = strtoul(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' ||
        parsed > UINT_MAX) {
        return false;
    }
    *value = (unsigned int)parsed;
    return true;
}

static int hex_value(char character)
{
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    if (character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    if (character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    return -1;
}

bool util_url_decode(const char *encoded, char *decoded, size_t capacity)
{
    if (encoded == NULL || decoded == NULL || capacity == 0) {
        return false;
    }

    size_t output_length = 0;
    for (size_t index = 0; encoded[index] != '\0'; ++index) {
        char value = encoded[index];
        if (value == '+') {
            value = ' ';
        } else if (value == '%') {
            const int high = hex_value(encoded[index + 1]);
            const int low = encoded[index + 1] == '\0'
                ? -1
                : hex_value(encoded[index + 2]);
            if (high < 0 || low < 0) {
                return false;
            }
            value = (char)((high << 4) | low);
            index += 2;
        }

        if (value == '\0' || output_length + 1 >= capacity) {
            return false;
        }
        decoded[output_length++] = value;
    }
    decoded[output_length] = '\0';
    return true;
}

void util_seed_random(unsigned int seed)
{
    srand(seed);
}

bool util_random_bounded(unsigned int exclusive_upper_bound, unsigned int *value)
{
    if (exclusive_upper_bound == 0 || value == NULL) {
        return false;
    }

    *value = (unsigned int)rand() % exclusive_upper_bound;
    return true;
}
