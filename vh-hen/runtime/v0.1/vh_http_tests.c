#include <assert.h>
#include <string.h>
#include "vh_http.h"

typedef struct read_step {
    const char *data;
    size_t length;
    long result;
} read_step;

typedef struct fake_reader {
    const read_step *steps;
    size_t count;
    size_t index;
} fake_reader;

static long fake_read(void *context, char *buffer, size_t capacity) {
    fake_reader *reader = (fake_reader *)context;
    if (reader->index >= reader->count) return 0;
    const read_step *step = &reader->steps[reader->index++];
    if (step->result != 0) return step->result;
    size_t amount = step->length < capacity ? step->length : capacity;
    memcpy(buffer, step->data, amount);
    return (long)amount;
}

static void expect_route(const char *request, vh_http_route expected) {
    assert(vh_http_route_request(request, strlen(request)) == expected);
}

static void test_request_reader(void) {
    const read_step fragmented[] = {
        {NULL, 0U, -4},
        {"GET /sta", 8U, 0},
        {"tus HTTP/1.1\r", 13U, 0},
        {"\nignored", 8U, 0}
    };
    fake_reader reader = {fragmented, sizeof(fragmented) / sizeof(fragmented[0]), 0U};
    char buffer[64];
    long received = vh_http_read_request_line(fake_read, &reader, buffer,
                                               sizeof(buffer), 4L);
    assert(received == 22L);
    assert(vh_http_route_request(buffer, (size_t)received) == VH_HTTP_STATUS);

    const read_step eof_steps[] = {{"GET /status", 11U, 0}};
    fake_reader eof_reader = {eof_steps, 1U, 0U};
    assert(vh_http_read_request_line(fake_read, &eof_reader, buffer,
                                     sizeof(buffer), 4L) == 11L);
    assert(vh_http_route_request(buffer, 11U) == VH_HTTP_BAD_REQUEST);

    const read_step full_steps[] = {{"12345678", 8U, 0}};
    fake_reader full_reader = {full_steps, 1U, 0U};
    char tiny[8];
    assert(vh_http_read_request_line(fake_read, &full_reader, tiny,
                                     sizeof(tiny), 4L) == -1L);
    assert(vh_http_read_request_line(NULL, &full_reader, tiny,
                                     sizeof(tiny), 4L) == -1L);
    assert(vh_http_read_request_line(fake_read, &full_reader, NULL,
                                     sizeof(tiny), 4L) == -1L);
    assert(vh_http_read_request_line(fake_read, &full_reader, tiny,
                                     0U, 4L) == -1L);
    assert(vh_http_read_request_line(fake_read, &full_reader, tiny,
                                     sizeof(tiny), 0L) == -1L);
    assert(vh_http_read_request_line(fake_read, &full_reader, tiny,
                                     sizeof(tiny), -4L) == -1L);
}


typedef struct fake_writer {
    char buffer[256];
    size_t used;
    size_t max_chunk;
    int interrupt_once;
    int fail;
} fake_writer;

static long fake_write(void *context, const char *buffer, size_t length) {
    fake_writer *writer = (fake_writer *)context;
    if (writer->interrupt_once) {
        writer->interrupt_once = 0;
        return -4L;
    }
    if (writer->fail) return 0L;
    size_t amount = length < writer->max_chunk ? length : writer->max_chunk;
    if (amount > sizeof(writer->buffer) - writer->used) return -1L;
    memcpy(writer->buffer + writer->used, buffer, amount);
    writer->used += amount;
    return (long)amount;
}

static void test_response_writer(void) {
    const char response[] =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 999\r\n"
        "Connection: close\r\n\r\n"
        "payload";
    const char expected[] =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 7\r\n"
        "Connection: close\r\n\r\n"
        "payload";
    fake_writer writer = {{0}, 0U, 3U, 1, 0};
    assert(vh_http_write_response(fake_write, &writer, response,
                                  sizeof(response) - 1U, 4L) ==
           (long)(sizeof(response) - 1U));
    assert(writer.used == sizeof(expected) - 1U);
    assert(memcmp(writer.buffer, expected, sizeof(expected) - 1U) == 0);


    const char multi_digit[] =
        "HTTP/1.1 200 OK\r\nContent-Length: 1\r\n\r\n1234567890";
    const char multi_digit_expected[] =
        "HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\n1234567890";
    writer.used = 0U;
    writer.interrupt_once = 0;
    assert(vh_http_write_response(fake_write, &writer, multi_digit,
                                  sizeof(multi_digit) - 1U, 4L) ==
           (long)(sizeof(multi_digit) - 1U));
    assert(writer.used == sizeof(multi_digit_expected) - 1U);
    assert(memcmp(writer.buffer, multi_digit_expected,
                  sizeof(multi_digit_expected) - 1U) == 0);

    const char empty_body[] =
        "HTTP/1.1 204 No Content\r\nContent-Length: 99\r\n\r\n";
    const char empty_body_expected[] =
        "HTTP/1.1 204 No Content\r\nContent-Length: 0\r\n\r\n";
    writer.used = 0U;
    assert(vh_http_write_response(fake_write, &writer, empty_body,
                                  sizeof(empty_body) - 1U, 4L) ==
           (long)(sizeof(empty_body) - 1U));
    assert(writer.used == sizeof(empty_body_expected) - 1U);
    assert(memcmp(writer.buffer, empty_body_expected,
                  sizeof(empty_body_expected) - 1U) == 0);

    const char no_length[] = "HTTP/1.1 200 OK\r\n\r\nbody";
    writer.used = 0U;
    assert(vh_http_write_response(fake_write, &writer, no_length,
                                  sizeof(no_length) - 1U, 4L) == -1L);
    assert(writer.used == 0U);

    const char prefixed_length[] =
        "HTTP/1.1 200 OK\r\nX-Content-Length: 4\r\n\r\nbody";
    writer.used = 0U;
    writer.fail = 0;
    assert(vh_http_write_response(fake_write, &writer, prefixed_length,
                                  sizeof(prefixed_length) - 1U, 4L) == -1L);
    assert(writer.used == 0U);

    const char duplicate_length[] =
        "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n"
        "Content-Length: 4\r\n\r\nbody";
    assert(vh_http_write_response(fake_write, &writer, duplicate_length,
                                  sizeof(duplicate_length) - 1U, 4L) == -1L);
    assert(writer.used == 0U);

    const char malformed_length[] =
        "HTTP/1.1 200 OK\r\nContent-Length: 4x\r\n\r\nbody";
    assert(vh_http_write_response(fake_write, &writer, malformed_length,
                                  sizeof(malformed_length) - 1U, 4L) == -1L);
    assert(writer.used == 0U);

    writer.used = 0U;
    writer.fail = 1;
    assert(vh_http_write_response(fake_write, &writer, response,
                                  sizeof(response) - 1U, 4L) == -1L);
    assert(vh_http_write_all(NULL, &writer, "x", 1U, 4L) == -1L);
    assert(vh_http_write_all(fake_write, &writer, "x", 1U, 0L) == -1L);
    assert(vh_http_write_all(fake_write, &writer, "x", 1U, -4L) == -1L);
}
int main(void) {
    test_request_reader();
    test_response_writer();
    expect_route("GET /status HTTP/1.1\r\nHost: localhost\r\n\r\n", VH_HTTP_STATUS);
    expect_route("GET /status HTTP/1.0\r\n\r\n", VH_HTTP_STATUS);
    expect_route("GET / HTTP/1.1\r\n\r\n", VH_HTTP_HOME);
    expect_route("GET /status?x=1 HTTP/1.1\r\n\r\n", VH_HTTP_NOT_FOUND);
    expect_route("GET /notify?message=hello HTTP/1.1\r\n", VH_HTTP_NOTIFY);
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
    char message[32];
    const char *notify = "GET /notify?message=VH+HEN%21 HTTP/1.1\r\n";
    assert(vh_http_decode_notification(notify, strlen(notify), message, sizeof(message)) == 1);
    assert(strcmp(message, "VH HEN!") == 0);
    const char *bad_notify = "GET /notify?message=%Q0 HTTP/1.1\r\n";
    assert(vh_http_decode_notification(bad_notify, strlen(bad_notify), message, sizeof(message)) == 0);
    assert(vh_http_decode_notification(notify, strlen(notify), message, 4U) == 0);
    const char *empty_notify = "GET /notify?message= HTTP/1.1\r\n";
    assert(vh_http_decode_notification(empty_notify, strlen(empty_notify), message, sizeof(message)) == 0);
    const char *extra_notify = "GET /notify?message=hello&x=y HTTP/1.1\r\n";
    assert(vh_http_decode_notification(extra_notify, strlen(extra_notify), message, sizeof(message)) == 0);
    const char *control_notify = "GET /notify?message=%0A HTTP/1.1\r\n";
    assert(vh_http_decode_notification(control_notify, strlen(control_notify), message, sizeof(message)) == 0);

    /* Encoded bytes must remain printable ASCII and may not add query fields. */
    const char *nul_notify = "GET /notify?message=%00 HTTP/1.1\r\n";
    const char *del_notify = "GET /notify?message=%7f HTTP/1.1\r\n";
    const char *utf8_notify = "GET /notify?message=%C3%A9 HTTP/1.1\r\n";
    const char *encoded_amp_notify = "GET /notify?message=hello%26x HTTP/1.1\r\n";
    const char *encoded_hash_notify = "GET /notify?message=hello%23x HTTP/1.1\r\n";
    const char *truncated_escape_notify = "GET /notify?message=abc% HTTP/1.1\r\n";
    const char *lower_hex_notify = "GET /notify?message=%2f HTTP/1.1\r\n";
    assert(vh_http_decode_notification(nul_notify, strlen(nul_notify), message, sizeof(message)) == 0);
    assert(vh_http_decode_notification(del_notify, strlen(del_notify), message, sizeof(message)) == 0);
    assert(vh_http_decode_notification(utf8_notify, strlen(utf8_notify), message, sizeof(message)) == 0);
    assert(vh_http_decode_notification(encoded_amp_notify, strlen(encoded_amp_notify), message, sizeof(message)) == 0);
    assert(vh_http_decode_notification(encoded_hash_notify, strlen(encoded_hash_notify), message, sizeof(message)) == 0);
    assert(vh_http_decode_notification(truncated_escape_notify, strlen(truncated_escape_notify), message, sizeof(message)) == 0);
    assert(vh_http_decode_notification(lower_hex_notify, strlen(lower_hex_notify), message, sizeof(message)) == 1);
    assert(strcmp(message, "/") == 0);
    assert(vh_http_decode_notification(notify, strlen(notify), message, 8U) == 1);
    assert(vh_http_decode_notification(notify, strlen(notify), message, 7U) == 0);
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
