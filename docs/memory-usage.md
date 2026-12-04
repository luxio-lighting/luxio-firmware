# Memory usage telemetry

Available from firmware build 49.

`GET_STATE` returns `Response.memory_usage` (field 24). All sizes are bytes.
The snapshot performs no allocations. It counts every registered ESP-IDF heap
once, including PSRAM when available, rather than adding overlapping capability
classes. Total is allocated plus free heap space, not the chip's advertised RAM:
static data, reserved RAM and allocator metadata are outside that total.

| Field | Meaning |
| --- | --- |
| `total`, `free` | Current aggregate heap capacity and available space |
| `leds` | Pixel frames, output buffer (including the SPI DMA frame where used), and transition object |
| `animations` | Lua allocator's live requested bytes, animation frame and retained source allocation |
| `controls` | Reserved request, response and state allocations |
| `matter` | Estimated heap reduction across Matter startup |
| `wifi` | Estimated heap reduction across Wi-Fi driver/interface startup and scan workspace allocation |
| `bluetooth` | Estimated heap reduction across Bluetooth service startup |
| `http` | Estimated heap reduction across HTTP server startup and handler registration |
| `matter_estimated`, `wifi_estimated`, `bluetooth_estimated`, `http_estimated` | True when the corresponding nonzero startup estimate is available |

Clients compute `used = total - free` and **System** as the
remainder after subtracting the seven named categories. Lua allocator overhead,
driver bookkeeping, task stacks, transport buffers and other untracked
allocations remain in that remainder. This is a RAM view, not saved-preset or
flash storage usage.

Matter, Wi-Fi, Bluetooth and HTTP API have separate entries based on startup
heap deltas, not exact live SDK ownership. Wi-Fi is sampled before HTTP starts;
Bluetooth is sampled next. The cloud task starts afterwards so Matter startup
cannot overlap those measurements. Wi-Fi connection events and other
asynchronous activity can still affect each delta. Later allocations, including
HTTP connection buffers, remain in System.

Estimates are bounded by remaining used memory in Wi-Fi, Bluetooth, HTTP, Matter
order to keep System nonnegative after reclamation. This bound does not make
attribution exact. Clients show ≈ beside each estimated value. Services that
never start report zero. The cloud task stack remains in System.

The iOS Simulator supplies explicitly labelled preview values. Older firmware
omits this message; clients must show available free-memory diagnostics without
inventing a total or component breakdown.

Validation: `tools/test-memory-usage.py` extracts the production snapshot and
checks tracked allocations, zero categories, the bounded service estimates and
aggregate PSRAM accounting with ASan/UBSan. Protocol tests cover nanopb and the
TypeScript/Swift codec. An ESP32-S3 application and recovery build passed; no
physical device was flashed or used for these tests.
