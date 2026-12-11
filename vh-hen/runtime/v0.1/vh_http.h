#ifndef VH_HTTP_H
#define VH_HTTP_H

#include <stddef.h>

#define VH_HTTP_MAX_REQUEST_LINE 256U

typedef long (*vh_http_read_fn)(void *context, char *buffer, size_t capacity);

typedef long (*vh_http_write_fn)(void *context, const char *buffer, size_t length);

/* Write the complete buffer, tolerating short writes and EINTR. */
static long vh_http_write_all(vh_http_write_fn write_fn, void *context,
                              const char *buffer, size_t length,
                              long interrupted_error) {
    if (write_fn == NULL || interrupted_error <= 0L ||
        (buffer == NULL && length != 0U)) return -1L;
    size_t used = 0U;
    while (used < length) {
        long count = write_fn(context, buffer + used, length - used);
        if (count == -interrupted_error) continue;
        if (count <= 0L || (size_t)count > length - used) return -1L;
        used += (size_t)count;
    }
    return (long)used;
}

/* Replace a static decimal Content-Length with the exact response body size. */
static long vh_http_write_response(vh_http_write_fn write_fn, void *context,
                                   const char *response, size_t length,
                                   long interrupted_error) {
    if (write_fn == NULL || response == NULL) return -1L;
    size_t separator = length;
    size_t length_field = length;
    size_t content_length_count = 0U;
    int has_separator = 0;
    static const char key[] = "Content-Length: ";
    for (size_t i = 0U; i < length; ++i) {
        if (separator == length && length - i >= 4U &&
            response[i] == '\r' && response[i + 1U] == '\n' &&
            response[i + 2U] == '\r' && response[i + 3U] == '\n') {
            separator = i + 4U;
            has_separator = 1;
            break;
        }
    }
    if (!has_separator) return -1L;

    /* A length field must be a complete header line, never a substring. */
    size_t line_start = 0U;
    while (line_start < separator - 2U) {
        size_t line_end = line_start;
        while (line_end + 1U < separator &&
               !(response[line_end] == '\r' && response[line_end + 1U] == '\n'))
            ++line_end;
        if (line_end + 1U >= separator) return -1L;
        if (line_end - line_start >= sizeof(key) - 1U) {
            size_t j = 0U;
            while (j < sizeof(key) - 1U &&
                   response[line_start + j] == key[j]) ++j;
            if (j == sizeof(key) - 1U) {
                ++content_length_count;
                length_field = line_start;
            }
        }
        line_start = line_end + 2U;
    }
    if (content_length_count != 1U || length_field >= separator)
        return -1L;

    size_t digits = length_field + sizeof("Content-Length: ") - 1U;
    size_t line_end = digits;
    while (line_end < separator && response[line_end] >= '0' &&
           response[line_end] <= '9') ++line_end;
    if (line_end == digits || separator - line_end < 2U ||
        response[line_end] != '\r' || response[line_end + 1U] != '\n')
        return -1L;

    size_t body_length = length - separator;
    long written = vh_http_write_all(write_fn, context, response, digits,
                                     interrupted_error);
    if (written != (long)digits) return -1L;

    char reversed[3U * sizeof(size_t) + 1U];
    size_t count = 0U;
    do {
        reversed[count++] = (char)('0' + (body_length % 10U));
        body_length /= 10U;
    } while (body_length != 0U && count < sizeof(reversed));

    while (count != 0U) {
        const char digit = reversed[--count];
        if (vh_http_write_all(write_fn, context, &digit, 1U,
                              interrupted_error) != 1L) return -1L;
    }
    written = vh_http_write_all(write_fn, context, response + line_end,
                                separator - line_end, interrupted_error);
    if (written != (long)(separator - line_end)) return -1L;
    written = vh_http_write_all(write_fn, context, response + separator,
                                length - separator, interrupted_error);
    if (written != (long)(length - separator)) return -1L;
    return (long)length;
}

/* Bounded, injectable request-line reader. Retries EINTR and stops at CRLF. */
static long vh_http_read_request_line(vh_http_read_fn read_fn, void *context,
                                      char *buffer, size_t capacity,
                                      long interrupted_error) {
    if (read_fn == NULL || buffer == NULL || capacity == 0U ||
        interrupted_error <= 0L) return -1;
    size_t used = 0U;
    while (used < capacity) {
        long count = read_fn(context, buffer + used, capacity - used);
        if (count == -interrupted_error) continue;
        if (count <= 0) return count < 0 ? count : (long)used;
        if ((size_t)count > capacity - used) return -1;
        used += (size_t)count;
        for (size_t i = 1U; i < used; ++i) {
            if (buffer[i - 1U] == '\r' && buffer[i] == '\n') return (long)(i + 1U);
        }
    }
    return -1;
}

typedef enum vh_http_route {
    VH_HTTP_BAD_REQUEST = 0,
    VH_HTTP_STATUS = 1,
    VH_HTTP_NOT_FOUND = 2,
    VH_HTTP_METHOD_NOT_ALLOWED = 3,
    VH_HTTP_NOTIFY = 4,
    VH_HTTP_HOME = 5
} vh_http_route;

static int vh_http_equal(const char *left, size_t left_length,
                         const char *right, size_t right_length) {
    if (left_length != right_length) return 0;
    for (size_t i = 0; i < left_length; ++i) {
        if (left[i] != right[i]) return 0;
    }
    return 1;
}

/*
 * Parse one bounded HTTP/1.x request line.
 * Reject controls, tabs, repeated separators, and overlong lines.
 * Headers and request bodies are intentionally not interpreted.
 */
static vh_http_route vh_http_route_request(const char *request, size_t length) {
    if (request == NULL || length < 4U) return VH_HTTP_BAD_REQUEST;

    size_t line_end = 0;
    while (line_end + 1U < length &&
           !(request[line_end] == '\r' && request[line_end + 1U] == '\n')) {
        const unsigned char ch = (unsigned char)request[line_end];
        if (ch < 0x20U || ch == 0x7fU) return VH_HTTP_BAD_REQUEST;
        ++line_end;
    }
    if (line_end + 1U >= length || line_end == 0U ||
        line_end > VH_HTTP_MAX_REQUEST_LINE) {
        return VH_HTTP_BAD_REQUEST;
    }

    size_t first_space = 0;
    while (first_space < line_end && request[first_space] != ' ') ++first_space;
    if (first_space == 0U || first_space >= line_end) return VH_HTTP_BAD_REQUEST;

    size_t second_space = first_space + 1U;
    while (second_space < line_end && request[second_space] != ' ') ++second_space;
    if (second_space == first_space + 1U || second_space >= line_end ||
        second_space + 1U >= line_end) {
        return VH_HTTP_BAD_REQUEST;
    }

    /* The request line must contain exactly two single-space separators. */
    for (size_t i = second_space + 1U; i < line_end; ++i) {
        if (request[i] == ' ') return VH_HTTP_BAD_REQUEST;
    }

    const size_t version_start = second_space + 1U;
    const size_t version_length = line_end - version_start;
    if (!vh_http_equal(request + version_start, version_length, "HTTP/1.1", 8U) &&
        !vh_http_equal(request + version_start, version_length, "HTTP/1.0", 8U)) {
        return VH_HTTP_BAD_REQUEST;
    }

    const int is_get = vh_http_equal(request, first_space, "GET", 3U);
    const int is_status_path =
        vh_http_equal(request + first_space + 1U,
                      second_space - first_space - 1U, "/status", 7U);

    if (!is_get) return VH_HTTP_METHOD_NOT_ALLOWED;
    if (is_status_path) return VH_HTTP_STATUS;
    if (vh_http_equal(request + first_space + 1U, second_space - first_space - 1U, "/", 1U)) return VH_HTTP_HOME;
    static const char prefix[] = "/notify?message=";
    const char *path = request + first_space + 1U;
    const size_t path_length = second_space - first_space - 1U;
    if (path_length > sizeof(prefix) - 1U &&
        vh_http_equal(path, sizeof(prefix) - 1U, prefix, sizeof(prefix) - 1U))
        return VH_HTTP_NOTIFY;
    return VH_HTTP_NOT_FOUND;
}

static int vh_http_decode_notification(const char *request, size_t length,
                                       char *output, size_t capacity) {
    if (output == NULL || capacity < 2U ||
        vh_http_route_request(request, length) != VH_HTTP_NOTIFY) return 0;
    size_t first = 0U;
    while (first < length && request[first] != ' ') ++first;
    size_t second = first + 1U;
    while (second < length && request[second] != ' ') ++second;
    size_t cursor = first + 1U + sizeof("/notify?message=") - 1U;
    size_t used = 0U;
    while (cursor < second) {
        unsigned char ch = (unsigned char)request[cursor++];
        if (ch == '%') {
            if (cursor + 1U >= second) return 0;
            unsigned char a = (unsigned char)request[cursor++];
            unsigned char b = (unsigned char)request[cursor++];
            int hi = a >= '0' && a <= '9' ? a-'0' : a >= 'A' && a <= 'F' ? a-'A'+10 : a >= 'a' && a <= 'f' ? a-'a'+10 : -1;
            int lo = b >= '0' && b <= '9' ? b-'0' : b >= 'A' && b <= 'F' ? b-'A'+10 : b >= 'a' && b <= 'f' ? b-'a'+10 : -1;
            if (hi < 0 || lo < 0) return 0;
            ch = (unsigned char)((hi << 4) | lo);
        } else if (ch == '+') ch = ' ';
        if (ch < 0x20U || ch > 0x7eU || ch == '&' || ch == '#') return 0;
        if (used + 1U >= capacity) return 0;
        output[used++] = (char)ch;
    }
    if (used == 0U) return 0;
    output[used] = '\0';
    return 1;
}

#endif
