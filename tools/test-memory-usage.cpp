#include "luxio.pb.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <memory>
#include <map>
#define CONFIG_IDF_TARGET_ESP32S3 1
#define CONFIG_SPIRAM 1
static size_t psramSize;
static bool esp_psram_is_initialized() { return psramSize != 0; }
static size_t esp_psram_get_size() { return psramSize; }
static char iram[102400], dram[116608];
static char *_iram_start = iram, *_iram_data_start = iram + 98304, *_iram_end = iram + sizeof(iram);
static char *_data_start = dram, *_heap_start = dram + sizeof(dram);
static char *_ext_ram_bss_start = nullptr, *_ext_ram_bss_end = nullptr;
static char *_ext_ram_noinit_start = nullptr, *_ext_ram_noinit_end = nullptr;
struct multi_heap_info_t { size_t total_allocated_bytes, total_free_bytes; } snapshot;
static void heap_caps_get_info(multi_heap_info_t *info, int caps) { assert(caps == 0); *info = snapshot; }
static std::map<void *, size_t> allocations;
static size_t heap_caps_get_allocated_size(void *ptr) { assert(ptr && allocations.count(ptr)); return allocations.at(ptr); }
static luxio_State state;
static std::unique_ptr<luxio_Request> controlRequest(new luxio_Request{});
static std::unique_ptr<luxio_Response> controlResponse(new luxio_Response{});
static std::unique_ptr<int> transition(new int{});
static int pixelData, ledData, animationData, sourceData;
static void *pixels = &pixelData, *ledBytes = &ledData, *animationPixels = &animationData, *activeAnimationSource = &sourceData;
static size_t luaMemory, matterMemoryEstimate, wifiMemoryEstimate, bluetoothMemoryEstimate, httpMemoryEstimate;
static void capture() {
  auto *response = controlResponse.get(); *response = {};
// PRODUCTION_SNAPSHOT
}
int main() {
 allocations = {{pixels, 1800}, {ledBytes, 2240}, {transition.get(), 128}, {animationPixels, 600}, {activeAnimationSource, 2048}, {controlRequest.get(), 1800}, {controlResponse.get(), 1500}, {&state, 4096}};
 luaMemory = 12000; matterMemoryEstimate = 30000; wifiMemoryEstimate = 40000; bluetoothMemoryEstimate = 10000; httpMemoryEstimate = 8000;
 snapshot = {120000, 80000}; capture();
 auto memory = controlResponse->memory_usage;
 assert(controlResponse->has_memory_usage && memory.total == 200000 && memory.free == 80000);
 assert(memory.leds == 4168 && memory.animations == 14648 && memory.controls == 7396);
 assert(memory.matter == 30000 && memory.matter_estimated);
 assert(memory.wifi == 40000 && memory.wifi_estimated);
 assert(memory.bluetooth == 10000 && memory.bluetooth_estimated);
 assert(memory.http == 8000 && memory.http_estimated);
 assert(memory.internal_ram == 524288 && memory.low_power_ram == 16384 && memory.psram == 0);
 assert(memory.ram_code == 98304 && memory.ram_static == 120704);
 assert(memory.ram_reserved == 121664);
 assert(memory.total + memory.ram_code + memory.ram_static + memory.ram_reserved == memory.internal_ram + memory.low_power_ram + memory.psram);
 // Reclaimed startup allocations cannot make the estimated Matter segment
 // exceed the actual remaining used heap, or make System negative.
 matterMemoryEstimate = 200000; capture(); memory = controlResponse->memory_usage;
 assert(memory.leds + memory.animations + memory.controls + memory.matter + memory.wifi + memory.bluetooth + memory.http == memory.total - memory.free);
 // No animation/Matter, plus a PSRAM-sized aggregate: never double-count pools.
 matterMemoryEstimate = wifiMemoryEstimate = bluetoothMemoryEstimate = httpMemoryEstimate = luaMemory = 0; animationPixels = activeAnimationSource = nullptr;
 psramSize = 4 * 1024 * 1024;
 snapshot = {160000, 2097152}; capture(); memory = controlResponse->memory_usage;
 assert(memory.total == 2257152 && memory.free == 2097152 && !memory.animations && !memory.matter && !memory.matter_estimated && !memory.wifi && !memory.wifi_estimated && !memory.bluetooth && !memory.bluetooth_estimated && !memory.http && !memory.http_estimated);
 assert(memory.leds == 4168 && memory.controls == 7396);
 assert(memory.psram == psramSize);
 assert(memory.total + memory.ram_code + memory.ram_static + memory.ram_reserved == memory.internal_ram + memory.low_power_ram + psramSize);
 // Full PSRAM capacity must include memory not registered as heap.
 assert(memory.ram_reserved > 2 * 1024 * 1024);
 puts("PASS: allocation-free memory snapshot, aggregate RAM/PSRAM, tracked allocations, zero categories and bounded Matter estimate");
}
