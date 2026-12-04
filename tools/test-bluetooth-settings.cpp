#include "luxio.pb.h"
#include "pb_encode.h"
#include "pb_decode.h"
#include <cassert>
#include <cstring>
#include <string>
#include <cstdio>
static luxio_State state;
static uint32_t radioRestartAt;
static luxio_State restartSnapshot;
static bool failStage;
static bool saveUpdateState() { if (failStage) return false; restartSnapshot = state; return true; }
static struct { bool resume; bool putBool(const char *, bool value) { resume = value; return true; } } prefs;
static unsigned millis() { return 100; }
static unsigned starts;
static size_t bluetoothMemoryEstimate;
static size_t heap_caps_get_free_size(int) { return starts ? 30000 : 100000; }
static void startBluetooth(const char *) { starts++; }
static int stateMutex, portMAX_DELAY;
static void xSemaphoreTake(int, int) {}
static void xSemaphoreGive(int) {}
static void defaults() {
// DEFAULT
}
static void bootBluetooth() {
// STARTUP
}
static std::string configure(luxio_Request *request) {
  auto &c = request->config;
  std::string error;
  do {
// RETAIN
// CHANGED
// STAGE
// RESUME
    state.config = c;
// RESTART
  } while (false);
  return error;
}
int main() {
 defaults(); assert(state.config.has_bluetooth && state.config.bluetooth.enabled);
 bootBluetooth(); assert(starts == 1 && bluetoothMemoryEstimate == 70000);
 luxio_Request request{}; request.config = state.config;
 request.config.bluetooth.enabled = false; request.config_preview = true;
 assert(!configure(&request).empty() && state.config.bluetooth.enabled && !radioRestartAt);
 request.config_preview = false;
 failStage = true;
 assert(!configure(&request).empty() && state.config.bluetooth.enabled && !radioRestartAt);
 failStage = false;
 state.on = false; state.brightness = 32; state.color.blue = 200;
 assert(configure(&request).empty() && !state.config.bluetooth.enabled && radioRestartAt == 1100);
 assert(prefs.resume && !restartSnapshot.config.bluetooth.enabled && !restartSnapshot.on && restartSnapshot.brightness == 32 && restartSnapshot.color.blue == 200);
 uint8_t bytes[luxio_Config_size]; auto encoder = pb_ostream_from_buffer(bytes, sizeof(bytes));
 assert(pb_encode(&encoder, luxio_Config_fields, &state.config));
 state.config = {}; auto decoder = pb_istream_from_buffer(bytes, encoder.bytes_written);
 assert(pb_decode(&decoder, luxio_Config_fields, &state.config)); defaults();
 assert(state.config.has_bluetooth && !state.config.bluetooth.enabled);
 starts = 0; bluetoothMemoryEstimate = 0; bootBluetooth();
 assert(!starts && !bluetoothMemoryEstimate);
 // An older client edits the name without sending the new feature field.
 radioRestartAt = 0; request.config = state.config; request.config.has_bluetooth = false;
 strcpy(request.config.name, "Renamed"); assert(configure(&request).empty());
 assert(!state.config.bluetooth.enabled && !radioRestartAt);
 request.config.has_bluetooth = true; request.config.bluetooth.enabled = true;
 assert(configure(&request).empty() && state.config.bluetooth.enabled && radioRestartAt == 1100);
 bootBluetooth(); assert(starts == 1 && bluetoothMemoryEstimate == 70000);
 puts("PASS: Bluetooth defaults on, explicit off persists, legacy edits retain off, preview rejected, restart scheduled, disabled boot skips Bluetooth allocations");
}
