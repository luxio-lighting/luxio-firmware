#include "luxio.pb.h"
#include "control_response.h"
#include "pb_decode.h"
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <string>
static bool denyObjects;
static size_t objectAllocations;
void *operator new(size_t size, const std::nothrow_t &) noexcept {
  objectAllocations++;
  if (denyObjects) return nullptr;
  try { return ::operator new(size); } catch (...) { return nullptr; }
}
static std::unique_ptr<luxio_Request> controlRequest;
static std::unique_ptr<luxio_Response> controlResponse;
static luxio_State state;
static bool animation;
static luxio_Color displayed;
static void stopAnimation() { animation = false; state.mode = luxio_Mode_COLOR; }
static void applyColor() { displayed = state.color; }
static uint32_t millis() { return 100; }
struct Transition { void begin(uint32_t) {} } fade;
static auto *transition = &fade;
static size_t dispatch(const uint8_t *input, size_t length, std::unique_ptr<uint8_t[]> &output) {
// PRODUCTION_ACQUIRE
  auto decoder = pb_istream_from_buffer(input, length);
  const bool decoded = pb_decode(&decoder, luxio_Request_fields, request);
  response->id = request->id;
  std::string error;
  if (!decoded) error = "Invalid Protobuf request";
  else switch (request->operation) {
// PRODUCTION_CONTROLS
    case luxio_Operation_SET_SCRIPT: assert(request->script); break;
    case luxio_Operation_SET_GRADIENT: assert(request->gradient); break;
    default: assert(false);
  }
  if (error.empty()) response->state = &state;
  else snprintf(response->error, sizeof(response->error), "%s", error.c_str());
  const size_t size = encodeControlResponse(*response, output, 0);
// PRODUCTION_RELEASE
  return size;
}
int main() {
// PRODUCTION_RESERVE
  auto *requestAddress = controlRequest.get(); auto *responseAddress = controlResponse.get();
  assert(objectAllocations == 2);
  denyObjects = true;
  void *(*volatile allocate)(size_t, const std::nothrow_t &) noexcept = &::operator new;
  assert(allocate(sizeof(luxio_Request), std::nothrow) == nullptr);
  assert(allocate(sizeof(luxio_Response), std::nothrow) == nullptr);
  const auto allocations = objectAllocations;
  strcpy(state.config.strip_type, "WS2805"); state.has_color = state.has_config = true;
  uint8_t bytes[8192];
  for (int round = 0; round < 100; ++round) {
    luxio_Request input{}; input.id = round + 1;
    luxio_Script script{}; script.source = const_cast<char *>("function loop() end");
    luxio_Gradient gradient{}; gradient.colors_count = 2;
    input.operation = round % 7 == 0 ? luxio_Operation_SET_SCRIPT : round % 7 == 1 ? luxio_Operation_SET_GRADIENT :
      round % 7 == 2 ? luxio_Operation_SET_POWER : round % 7 == 3 ? luxio_Operation_SET_COLOR :
      round % 7 == 4 ? luxio_Operation_SET_BRIGHTNESS : luxio_Operation_GET_STATE;
    if (input.operation == luxio_Operation_SET_SCRIPT) input.script = &script;
    if (input.operation == luxio_Operation_SET_GRADIENT) input.gradient = &gradient;
    input.on = round % 2; input.has_color = true; input.color.red = 42; input.brightness = 123;
    auto encoder = pb_ostream_from_buffer(bytes, sizeof(bytes)); assert(pb_encode(&encoder, luxio_Request_fields, &input));
    animation = true;
    std::unique_ptr<uint8_t[]> output;
    const bool malformed = round % 7 == 6;
    size_t size = dispatch(bytes, encoder.bytes_written - (malformed ? 1 : 0), output);
    assert(size && output);
    luxio_Response decoded{}; auto decoder = pb_istream_from_buffer(output.get(), size);
    assert(pb_decode(&decoder, luxio_Response_fields, &decoded));
    assert(decoded.id == input.id);
    assert(bool(decoded.error[0]) == malformed);
    if (!malformed) {
      assert(decoded.state);
      if (input.operation == luxio_Operation_SET_POWER) assert(decoded.state->on == input.on);
      if (input.operation == luxio_Operation_SET_COLOR) assert(!animation && displayed.red == 42 && decoded.state->on);
      if (input.operation == luxio_Operation_SET_BRIGHTNESS) assert(decoded.state->brightness == 123);
    }
    pb_release(luxio_Response_fields, &decoded);
    assert(controlRequest.get() == requestAddress && controlResponse.get() == responseAddress);
    assert(!controlRequest->script && !controlRequest->gradient && !controlRequest->id);
    assert(!controlResponse->state && !controlResponse->id && !controlResponse->error[0]);
    assert(objectAllocations == allocations);
  }
  puts("PASS: controls reuse boot-reserved storage under object-allocation failure; dynamic payloads and malformed requests leave no stale state");
}
