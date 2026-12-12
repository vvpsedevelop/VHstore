# Rest Mode validation plan

Rest Mode is a separate capability gate, not implied by PRX loading.

1. Establish baseline: plugin loaded, idle, console awake.
2. Start a legal test torrent with stable seed availability and record bytes, peers, and timestamps.
3. Close VHstore. Confirm the PRX remains loaded and download progress advances.
4. Enter Rest Mode with the system's network connectivity setting explicitly enabled.
5. Wake the console and verify that the service reports whether the transfer continued, paused, or disconnected.
6. Repeat at least 10 cycles, including network interruption and low-storage cases.
7. Verify resume integrity by rechecking all completed pieces.

Pass criteria:
- No console crash, database repair, or corrupted output.
- Every completed piece passes SHA-1 verification.
- State and byte counters survive each cycle.
- No false progress is reported while the system is suspended.

Until every criterion passes on the target console and GoldHEN build, Rest Mode support remains unsupported.