#include <assert.h>
#include <string.h>
#include "vh_http.h"

static void expect_route(const char *request, vh_http_route expected) {
    assert(vh_http_route_request(request, strlen(request)) == expected);
}

int main(void) {
    expect_route("GET /status HTTP/1.1\r\nHost: localhost\r\n\r\n", VH_HTTP_STATUS);
    expect_route("GET /status HTTP/1.0\r\n\r\n", VH_HTTP_STATUS);
    expect_route("GET / HTTP/1.1\r\n\r\n", VH_HTTP_NOT_FOUND);
    expect_route("GET /status?x=1 HTTP/1.1\r\n\r\n", VH_HTTP_NOT_FOUND);
    expect_route("POST /status HTTP/1.1\r\n\r\n", VH_HTTP_METHOD_NOT_ALLOWED);
    expect_route("GET /status HTTP/2.0\r\n", VH_HTTP_BAD_REQUEST);
    expect_route("GET /status HTTP/1.1", VH_HTTP_BAD_REQUEST);
    expect_route("GET  HTTP/1.1\r\n", VH_HTTP_BAD_REQUEST);
    expect_route("GET /status  HTTP/1.1\r\n", VH_HTTP_BAD_REQUEST);
    expect_route("GET\t/status HTTP/1.1\r\n", VH_HTTP_BAD_REQUEST);
    expect_route("GET /status HTTP/1.1\n", VH_HTTP_BAD_REQUEST);
    expect_route("GET /status HTTP/1.1\r\n", VH_HTTP_STATUS);
    expect_route(" get /status HTTP/1.1\r\n", VH_HTTP_BAD_REQUEST);
    expect_route("get /status HTTP/1.1\r\n", VH_HTTP_METHOD_NOT_ALLOWED);
    expect_route("GET /status HTTP/1.1 \r\n", VH_HTTP_BAD_REQUEST);
    expect_route("GET /status HTTP/1.1\r\nignored", VH_HTTP_STATUS);
    expect_route("GET /status\x7f HTTP/1.1\r\n", VH_HTTP_BAD_REQUEST);
    expect_route("GET /status\x01 HTTP/1.1\r\n", VH_HTTP_BAD_REQUEST);
    expect_route("DELETE /status HTTP/1.1\r\n", VH_HTTP_METHOD_NOT_ALLOWED);
    assert(vh_http_route_request(NULL, 0U) == VH_HTTP_BAD_REQUEST);
    assert(vh_http_route_request("GET /status HTTP/1.1\r\n", 0U) == VH_HTTP_BAD_REQUEST);
    assert(vh_http_route_request(NULL, 32U) == VH_HTTP_BAD_REQUEST);

    /* Every incomplete prefix before CRLF must fail closed. */
    const char *complete = "GET /status HTTP/1.1\r\n";
    for (size_t i = 0U; i < strlen(complete) - 2U; ++i) {
        assert(vh_http_route_request(complete, i) == VH_HTTP_BAD_REQUEST);
    }

    /* The documented request-line limit is inclusive. */
    char boundary[VH_HTTP_MAX_REQUEST_LINE + 2U];
    memset(boundary, 'x', sizeof(boundary));
    memcpy(boundary, "GET ", 4U);
    boundary[sizeof(boundary) - 11U] = ' ';
    memcpy(boundary + sizeof(boundary) - 10U, "HTTP/1.1", 8U);
    boundary[sizeof(boundary) - 2U] = '\r';
    boundary[sizeof(boundary) - 1U] = '\n';
    assert(vh_http_route_request(boundary, sizeof(boundary)) == VH_HTTP_NOT_FOUND);

    char oversized[VH_HTTP_MAX_REQUEST_LINE + 4U];
    memset(oversized, 'A', sizeof(oversized));
    oversized[sizeof(oversized) - 2U] = '\r';
    oversized[sizeof(oversized) - 1U] = '\n';
    assert(vh_http_route_request(oversized, sizeof(oversized)) == VH_HTTP_BAD_REQUEST);
    return 0;
}
