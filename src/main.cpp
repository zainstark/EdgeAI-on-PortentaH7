#include <Arduino.h>
#include <math.h>
#include <Chirale_TensorFlowLite.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"

#if (defined(GESTURE_MODEL_96) + defined(GESTURE_MODEL_128) + \
     defined(GESTURE_MODEL_190) + defined(GESTURE_MODEL_234)) > 1
#error "Select only one GESTURE_MODEL_* option"
#endif

#if !defined(GESTURE_MODEL_96) && !defined(GESTURE_MODEL_128) && \
    !defined(GESTURE_MODEL_190) && !defined(GESTURE_MODEL_234)
#define GESTURE_MODEL_190
#endif

#if defined(GESTURE_MODEL_96)
#include "models/mnv2_050_int8_data.h"
#elif defined(GESTURE_MODEL_128)
#include "models/mnv2_050_128_int8_data.h"
#elif defined(GESTURE_MODEL_190)
#include "models/mnv2_050_190_int8_data.h"
#elif defined(GESTURE_MODEL_234)
#include "models/mnv_050_234_int8.h"
#else
#error "Unsupported gesture model selection"
#endif

#if defined(GESTURE_MODEL_96)
constexpr size_t ARENA_SIZE = 250 * 1024;
alignas(16) static uint8_t arena_storage[ARENA_SIZE];
static uint8_t* arena = arena_storage;
#else
#include <SDRAM.h>
constexpr size_t ARENA_SIZE = 2 * 1024 * 1024;
static uint8_t* arena;
#endif

#include "camera.h"
#include "himax.h"                 // HM0360 shield: "hm0360.h"

HM01B0 sensor;                     // HM0360 shield: HM0360 sensor;
Camera cam(sensor);
FrameBuffer fb;
uint8_t img[96 * 96];

tflite::MicroInterpreter* interpreter;

void fail(const char* msg) {
  while (true) { Serial.println(msg); delay(1000); }
}

void setup() {
  Serial.begin(115200);
  while (!Serial);                 // waits for viewer.py or a serial monitor

#if !defined(GESTURE_MODEL_96)
  if (SDRAM.begin() != 1) fail("SDRAM init failed");
  void* arena_allocation = SDRAM.malloc(ARENA_SIZE + 15);
  if (arena_allocation == nullptr) fail("SDRAM arena allocation failed");
  const uintptr_t arena_address =
      (reinterpret_cast<uintptr_t>(arena_allocation) + 15u) &
      ~static_cast<uintptr_t>(15u);
  arena = reinterpret_cast<uint8_t*>(arena_address);
#endif

  static tflite::AllOpsResolver resolver;
  static tflite::MicroInterpreter interp(
      tflite::GetModel(model_data), resolver, arena, ARENA_SIZE);
  interpreter = &interp;

  if (interpreter->AllocateTensors() != kTfLiteOk) fail("AllocateTensors failed");
  TfLiteTensor* input = interpreter->input(0);
  if (input->type != kTfLiteInt8 || input->dims->size != 4 ||
      input->dims->data[0] != 1 || input->dims->data[1] <= 0 ||
      input->dims->data[1] > 240 || input->dims->data[2] <= 0 ||
      input->dims->data[2] > 240 || input->dims->data[3] != 1 ||
      input->bytes != static_cast<size_t>(input->dims->data[1]) *
                          input->dims->data[2] ||
      input->params.scale <= 0.0f) {
    fail("unsupported model input tensor");
  }
  TfLiteTensor* output = interpreter->output(0);
  if (output->type != kTfLiteInt8 || output->bytes == 0 ||
      output->params.scale <= 0.0f) {
    fail("unsupported model output tensor");
  }
  if (!cam.begin(CAMERA_R320x240, CAMERA_GRAYSCALE, 30)) fail("camera init failed");
}

void loop() {
  if (cam.grabFrame(fb, 3000) != 0) {
    Serial.println("frame grab failed");
    return;
  }
  uint8_t* frame = fb.getBuffer();
  TfLiteTensor* in = interpreter->input(0);
  const int input_height = in->dims->data[1];
  const int input_width = in->dims->data[2];

  // Centre-crop 320x240 to 240x240, then resize to the selected model input.
  for (int y = 0; y < input_height; y++) {
    const int source_y = y * 240 / input_height;
    for (int x = 0; x < input_width; x++) {
      const int source_x = x * 240 / input_width;
      const uint8_t pixel = frame[source_y * 320 + 40 + source_x];
      const float normalized = pixel * (2.0f / 255.0f) - 1.0f;
      int32_t quantized =
          lroundf(normalized / in->params.scale) + in->params.zero_point;
      if (quantized < INT8_MIN) quantized = INT8_MIN;
      if (quantized > INT8_MAX) quantized = INT8_MAX;
      in->data.int8[y * input_width + x] = static_cast<int8_t>(quantized);
    }
  }

  // Keep the serial viewer's preview packet at its established 96x96 size.
  for (int y = 0; y < 96; y++) {
    const int source_y = y * 240 / 96;
    for (int x = 0; x < 96; x++) {
      const int source_x = x * 240 / 96;
      img[y * 96 + x] = frame[source_y * 320 + 40 + source_x];
    }
  }

  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Invoke failed");
    return;
  }

  TfLiteTensor* out = interpreter->output(0);
  uint8_t best = 0;
  for (size_t i = 1; i < out->bytes; i++) {
    if (out->data.int8[i] > out->data.int8[best]) best = i;
  }
  float score = (out->data.int8[best] - out->params.zero_point) * out->params.scale;

  // packet read by viewer.py
  Serial.write("IMG!", 4);
  Serial.write(best);
  Serial.write((uint8_t*)&score, 4);
  Serial.write(img, sizeof(img));
}