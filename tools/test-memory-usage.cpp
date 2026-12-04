#include "luxio.pb.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <memory>
#include <map>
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
 // Reclaimed startup allocations cannot make the estimated Matter segment
 // exceed the actual remaining used heap, or make System negative.
 matterMemoryEstimate = 200000; capture(); memory = controlResponse->memory_usage;
 assert(memory.leds + memory.animations + memory.controls + memory.matter + memory.wifi + memory.bluetooth + memory.http == memory.total - memory.free);
 // No animation/Matter, plus a PSRAM-sized aggregate: never double-count pools.
 matterMemoryEstimate = wifiMemoryEstimate = bluetoothMemoryEstimate = httpMemoryEstimate = luaMemory = 0; animationPixels = activeAnimationSource = nullptr;
 snapshot = {160000, 2097152}; capture(); memory = controlResponse->memory_usage;
 assert(memory.total == 2257152 && memory.free == 2097152 && !memory.animations && !memory.matter && !memory.matter_estimated && !memory.wifi && !memory.wifi_estimated && !memory.bluetooth && !memory.bluetooth_estimated && !memory.http && !memory.http_estimated);
 assert(memory.leds == 4168 && memory.controls == 7396);
 puts("PASS: allocation-free memory snapshot, aggregate RAM/PSRAM, tracked allocations, zero categories and bounded Matter estimate");
}
