# Control memory protection — 4 December 2026

A user reported that Luxio Bedroom (LX0001, ESP32-S3 without PSRAM) stopped appearing on Wi-Fi and returned `Not enough memory for this request` over Bluetooth. Its last cloud address did not answer HTTP. This confirms the reported control allocation failure but does not identify which subsystem consumed or fragmented the heap. After the user power-cycled it, a read-only check reported build 47, 177 SK6812 LEDs, a static gradient, no PSRAM, 31,408 bytes free and a 21,492-byte largest block. Wi-Fi RSSI was -92 dBm; Matter was inactive under the existing S3 PSRAM requirement. The restart restored connectivity but erased the pre-failure memory evidence. No animation was started, no settings were changed, and no further physical-device testing was performed at the user’s request.

The local firmware change reserves one Request and Response workspace during startup, before radios and animations start. All dispatch transports already share `stateMutex`; the workspace is reused inside that lock. Decoded request allocations are released after each command, while borrowed response pointers are cleared without releasing the live state or scan cache. This removes the per-command large object allocations that produced the reported error. Payload decoding and reply encoding still require heap memory.

On devices without PSRAM, Lua growth now checks internal heap availability as well as its existing 128 KiB ceiling. Growth is rejected if it would leave less than 16 KiB free, or if the largest available block cannot accommodate the requested allocation plus 8 KiB. Shrinking/freeing remains allowed. PSRAM-backed Lua retains its existing allocation path and does not fall back into internal RAM. These are conservative admission checks, not a reservation against allocations by concurrent radio tasks or a fix for an unidentified leak. A failing animation follows the existing protected Lua error path and releases its VM.

GET_STATE also checks failure of its temporary access-point diagnostic allocation instead of passing a null pointer to the Wi-Fi API.

Validation:

- Production workspace setup/acquire/release and basic control branches pass with new object allocations denied. Repeated animation/gradient payloads, malformed messages, state reads, power, color and brightness commands verify cleanup and no stale replies under AddressSanitizer/UndefinedBehaviorSanitizer.
- The actual Lua allocator and scheduler pass simulated low-total-memory and fragmentation cases, shrink/free under pressure, PSRAM isolation, and a growing Lua table that exhausts its allowed headroom and releases the VM.
- The full firmware host/protocol/storage suite and TypeScript check pass.
- ESP32-S3 application and recovery builds pass. Application: 2,263,072 / 2,621,440 bytes; recovery: 1,015,104 / 1,179,648 bytes. Checked control stack usage remains 2,176 / 4,096 bytes.

The initial local S3 compilation used build number 47; the public release is assigned build 48. The user explicitly requested publication without further debugging on the bedroom strip. This change has host fault-injection and build validation, but has not been hardware-qualified on that controller. No controller has been flashed as part of this investigation. Build 48 is now published on channel 0 for all six targets; CI and independent signed public-download verification passed. Publication results are recorded in `release-status.md`.
