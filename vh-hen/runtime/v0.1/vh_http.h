#ifndef VH_HTTP_H
#define VH_HTTP_H

#include <stddef.h>

typedef enum vh_http_route {
    VH_HTTP_BAD_REQUEST = 0,
    VH_HTTP_STATUS = 1,
    VH_HTTP_NOT_FOUND = 2,
    VH_HTTP_METHOD_NOT_ALLOWED = 3
} vh_http_route;

static int vh_http_equal(const char *left, size_t left_length,
                         const char *right, size_t right_length) {
    if (left_length != right_length) return 0;
    for (size_t i = 0; i < left_length; ++i) {
        if (left[i] != right[i]) return 0;
    }
    return 1;
}

/* Parse only the bounded HTTP request line. No dynamic allocation. */
static vh_http_route vh_http_route_request(const char *request, size_t length) {
    if (request == NULL || length < 4U) return VH_HTTP_BAD_REQUEST;

    size_t line_end = 0;
    while (line_end + 1U < length &&
           !(request[line_end] == '\r' && request[line_end + 1U] == '\n')) {
        ++line_end;
    }
    if (line_end + 1U >= length) return VH_HTTP_BAD_REQUEST;

    size_t first_space = 0;
    while (first_space < line_end && request[first_space] != ' ') ++first_space;
    if (first_space == 0U || first_space >= line_end) return VH_HTTP_BAD_REQUEST;

    size_t second_space = first_space + 1U;
    while (second_space < line_end && request[second_space] != ' ') ++second_space;
    if (second_space == first_space + 1U || second_space >= line_end) {
        return VH_HTTP_BAD_REQUEST;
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
    return is_status_path ? VH_HTTP_STATUS : VH_HTTP_NOT_FOUND;
}

#endif
