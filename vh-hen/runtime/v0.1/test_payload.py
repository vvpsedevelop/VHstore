import pathlib
import sys

source_path = pathlib.Path(__file__).with_name("vh_payload.c")
source = source_path.read_text(encoding="utf-8")
binary_path = pathlib.Path(sys.argv[1])
binary = binary_path.read_bytes()

assert 256 <= len(binary) <= 16384, f"unexpected payload size: {len(binary)}"
assert not binary.startswith(b"\x7fELF"), "payload must be a flat image, not an ELF container"
assert b"VH HEN" in binary
assert b"HTTP/1.1 200 OK" in binary
assert "port 9021" in source
assert b"HTTP/1.1 200 OK" in binary
assert b"VH HEN" in binary
assert "Content-Length: 89" in source
assert "vh_http_route_request" in source
assert "vh_not_found_response" in source
assert "vh_method_response" in source
assert "vh_bad_request_response" in source
body = b'{"name":"VH HEN","version":"0.1.1-alpha","state":"active","uid":0,"services":["status"]}\n'
assert len(body) == 89, f"HTTP body length mismatch: {len(body)}"
assert "SYS_getuid 24" in source
assert "SYS_socket 97" in source and "SYS_bind 104" in source and "SYS_listen 106" in source
print(f"VH HEN payload checks passed ({len(binary)} bytes)")

assert "#define VH_EINTR 4" in source
assert "if(n==-VH_EINTR)continue;" in source
assert "if(n<=0||(u64)n>length-offset)return n;" in source
