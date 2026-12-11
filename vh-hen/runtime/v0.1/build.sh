#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="$HERE/out"
if [ "$#" -gt 0 ]; then OUT="$1"; fi
mkdir -p "$OUT"
clang -std=c11 -O2 -Wall -Wextra -Werror "$HERE/vh_http_tests.c" -o "$OUT/vh_http_tests"
"$OUT/vh_http_tests"
echo "VH HTTP host tests passed"
clang -target x86_64-unknown-freebsd -O2 -c "$HERE/vh_payload.c" -o "$OUT/vh_payload.o" -ffreestanding -fPIC -fno-stack-protector -fno-builtin -fno-asynchronous-unwind-tables -fno-unwind-tables -mno-red-zone -Wall -Wextra -Werror
ld.lld -m elf_x86_64 -T "$HERE/linker.ld" -o "$OUT/vh_payload.elf" "$OUT/vh_payload.o"
if readelf -r "$OUT/vh_payload.elf" | grep -q 'R_X86_64_'; then echo "Unexpected relocations in flat payload" >&2; exit 1; fi
entry="$(readelf -h "$OUT/vh_payload.elf" | awk '/Entry point address/ {print $4}')"
if [ "$entry" != "0x0" ]; then echo "Payload entry must be at offset zero, got $entry" >&2; exit 1; fi
objcopy -O binary "$OUT/vh_payload.elf" "$OUT/vh_payload.bin"
size="$(wc -c < "$OUT/vh_payload.bin")"
if [ "$size" -lt 256 ] || [ "$size" -gt 16384 ]; then echo "Unexpected payload size: $size bytes" >&2; exit 1; fi
echo "VH HEN payload built: $size bytes"
