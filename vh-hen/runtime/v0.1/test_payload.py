import ast
import re

import pathlib
import sys

source_path = pathlib.Path(__file__).with_name("vh_payload.c")
source = source_path.read_text(encoding="utf-8")
http_header = source_path.with_name("vh_http.h").read_text(encoding="utf-8")
binary_path = pathlib.Path(sys.argv[1])
binary = binary_path.read_bytes()

assert 256 <= len(binary) <= 16384, f"unexpected payload size: {len(binary)}"
assert not binary.startswith(b"\x7fELF"), "payload must be a flat image, not an ELF container"
assert b"VH HEN" in binary
assert b"HTTP/1.1 200 OK" in binary
assert "port 9021" in source
# IPv4 loopback only: the status listener must not be reachable from the LAN.
assert "address.address_be=0x0100007fU" in source
assert "address.port_be=0x3D23" in source  # network byte order for TCP 9021 on x86-64
assert "address.family=2" in source  # AF_INET
bind_at=source.index("SYS_bind,server")
listen_at=source.index("SYS_listen,server")
assert bind_at < listen_at, "listener must bind before listen"
assert b"HTTP/1.1 200 OK" in binary
assert b"VH HEN" in binary
assert "Content-Length: 98" in source
assert "vh_http_route_request" in source
assert "vh_http_decode_notification" in source
assert "VH_HTTP_HOME" in source
assert "vh_not_found_response" in source
assert "vh_method_response" in source
assert "vh_bad_request_response" in source
body = b'{"name":"VH HEN","version":"0.1.2-alpha","state":"active","uid":0,"services":["status","notify"]}\n'
assert len(body) == 98, f"HTTP body length mismatch: {len(body)}"
assert "SYS_getuid 24" in source
assert "SYS_socket 97" in source and "SYS_bind 104" in source and "SYS_listen 106" in source
assert "i64 result=n; unsigned char error;" in source
assert ':"+a"(result)' in source and '"cc"' in source, "syscall wrapper must model RAX and condition-code clobbers"
print(f"VH HEN payload checks passed ({len(binary)} bytes)")

assert "#define VH_EINTR 4" in source
assert "if(n<=0||(u64)n>length-offset)return n;" in source



# Keep every hard-coded HTTP Content-Length synchronized with its actual body.
for response_name in (
    "vh_home_response",
    "vh_status_response",
    "vh_notify_response",
    "vh_notify_failed_response",
    "vh_not_found_response",
    "vh_method_response",
    "vh_bad_request_response",
):
    match = re.search(
        rf'static const char {response_name}\[\]\s*=\s*(?P<parts>(?:"(?:\\.|[^"\\])*"\s*)+);',
        source,
        flags=re.DOTALL,
    )
    assert match, f"missing response constant: {response_name}"
    literals = re.findall(r'"(?:\\.|[^"\\])*"', match.group("parts"))
    response = "".join(ast.literal_eval(item) for item in literals)
    headers, separator, body_text = response.partition("\r\n\r\n")
    assert separator, f"missing header/body separator: {response_name}"
    length_match = re.search(r"(?im)^Content-Length: (\d+)\r?$", headers)
    assert length_match, f"missing Content-Length: {response_name}"
    actual_length = len(body_text.encode("utf-8"))
    declared_length = int(length_match.group(1))
    assert declared_length == actual_length, (
        f"{response_name}: Content-Length {declared_length} != body bytes {actual_length}"
    )
# TCP may split a request line across reads; the payload must accumulate it.
assert "vh_http_read_request_line" in source
assert "vh_socket_read" in source
assert "vh_http_read_request_line" in http_header
assert "while (used < capacity)" in http_header
assert "count == -interrupted_error" in http_header
assert "if(client==-VH_EINTR)continue;" in source

# CRLF detection must use single-character C escapes, not multi-character constants.

# The runtime writer replaces stale decimal lengths using the exact body bytes.
assert "static i64 vh_write_response(" in source
assert "const char *digits=length_field+16U;" in source
assert "u64 body_length=total_length-(u64)(separator-response);" in source
assert "vh_write_all(fd,separator,total_length-(u64)(separator-response))" in source
assert "if(!separator&&response[i]==" in source and "separator=response+i+4U" in source
