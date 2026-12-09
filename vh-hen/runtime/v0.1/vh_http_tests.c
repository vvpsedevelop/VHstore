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
    expect_route("POST /status HTTP/1.1\r\n\r\n", VH_HTTP_METHOD_NOT_ALLOWED);
    expect_route("GET /status HTTP/2.0\r\n\r\n", VH_HTTP_BAD_REQUEST);
    expect_route("GET /status HTTP/1.1", VH_HTTP_BAD_REQUEST);
    expect_route("GET  HTTP/1.1\r\n", VH_HTTP_BAD_REQUEST);
    assert(vh_http_route_request(NULL, 0U) == VH_HTTP_BAD_REQUEST);
    return 0;
}
