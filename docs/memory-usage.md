# Memory usage telemetry

Available from firmware build 49.

`GET_STATE` returns `Response.memory_usage` (field 24). All sizes are bytes.
The snapshot performs no allocations. It counts every registered ESP-IDF heap
once, including PSRAM and RTC/low-power heap when available, rather than adding
overlapping capability classes. `total` retains its allocated-plus-free heap
meaning for existing clients. New physical capacity fields let clients account
for all chip SRAM and detected PSRAM, including memory outside the heap.

| Field | Meaning |
| --- | --- |
| `total`, `free` | Current aggregate heap capacity and available space |
| `internal_ram`, `low_power_ram`, `psram` | Physical main SRAM, RTC/low-power SRAM and initialized PSRAM capacities; their sum is the full bar total |
| `ram_code` | Linked RAM-resident instructions and vectors; excludes flash-resident code |
| `ram_static` | Linked static data, BSS and no-init sections in main SRAM and PSRAM, including IRAM data |
| `ram_reserved` | Physical capacity minus heap, RAM code and static data; includes caches, ROM/SDK reservations, unavailable PSRAM and heap metadata |
| `leds` | Pixel frames, output buffer (including the SPI DMA frame where used), and transition object |
| `animations` | Lua allocator's live requested bytes, animation frame and retained source allocation |
| `controls` | Reserved request, response and state allocations |
| `matter` | Estimated heap reduction across Matter startup |
| `wifi` | Estimated heap reduction across Wi-Fi driver/interface startup and scan workspace allocation |
| `bluetooth` | Estimated heap reduction across Bluetooth service startup |
| `http` | Estimated heap reduction across HTTP server startup and handler registration |
| `matter_estimated`, `wifi_estimated`, `bluetooth_estimated`, `http_estimated` | True when the corresponding nonzero startup estimate is available |

With physical capacity fields, clients compute `capacity = internal_ram +
low_power_ram + psram`, `used = capacity - free`, and add Firmware Code,
Static Data and Reserved to the bar. Without them, the existing heap bar remains
labelled **Heap Total**. **System** always uses `total - free` (heap-only) minus
the seven runtime categories, so non-heap bytes are not counted twice. Lua allocator overhead,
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
TypeScript/Swift codec. An ESP32-S3 build 51 application and recovery build passed.

USB validation on an LX0001 ESP32-S3 (4 MiB flash, no PSRAM) confirmed build 51
boots and responds to three state requests. Physical RAM was 540672 bytes
(528 KiB): heap 254380, firmware code 99328, static data 116608 and reserved
70356 bytes. These sum exactly to physical capacity. The application was read
back and SHA-256 verified; NVS settings/identity and saved presets were unchanged.
A complete pre-flash backup was saved locally. No lighting commands were sent.

## Physical capacity accounting (build 51, not yet released)

| Target | Main SRAM | RTC / low-power SRAM |
| --- | ---: | ---: |
| ESP32 | 520 KiB | 16 KiB |
| ESP32-S3 | 512 KiB | 16 KiB |
| ESP32-S31 | 512 KiB | 32 KiB |
| ESP32-C3 | 400 KiB | 8 KiB |
| ESP32-C5 | 384 KiB | 16 KiB |
| ESP32-C6 | 512 KiB | 16 KiB |

Capacities follow Espressif's [chip comparison](https://docs.espressif.com/projects/esp-idf/en/v5.0/esp32/hw-reference/chip-series-comparison.html),
[S3](https://www.espressif.com/en/chip/esp32-s3-en),
[S31](https://documentation.espressif.com/esp32-s31_datasheet_en.pdf),
[C5](https://documentation.espressif.com/esp32-c5_datasheet_en.pdf) and
[C6](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf) specifications.
RTC SRAM is included because ESP-IDF can register part of it as heap. For an S3
without PSRAM the full total is 528 KiB. ROM and flash are not RAM and are excluded.

PSRAM capacity comes from `esp_psram_get_size()` only after successful
initialization, not Arduino's heap-only `getPsramSize()`. Inaccessible PSRAM
capacity remains Reserved, never Free. Static and code sizes use linker symbols;
the overlapping `.dram0.dummy` reservation is not counted a second time. These
segments are bounded by capacity outside the heap to accommodate SDK memory
reclamation. RTC static storage and other non-heap reservations remain Reserved.
All segment sizes plus Free must exactly equal physical capacity. Clients reject
inconsistent snapshots rather than drawing an overflowing bar.
