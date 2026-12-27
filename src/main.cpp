#include <Arduino.h>
#include <Chirale_TensorFlowLite.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "models/mnv2_050_int8_data.h"
#include "camera.h"
#include "himax.h"                 // HM0360 shield: "hm0360.h"

HM01B0 sensor;                     // HM0360 shield: HM0360 sensor;
Camera cam(sensor);
FrameBuffer fb;
uint8_t img[96 * 96];

// reduced from 380 KB to leave RAM for the camera frame
constexpr int ARENA_SIZE = 250 * 1024;
alignas(16) static uint8_t arena[ARENA_SIZE];

tflite::MicroInterpreter* interpreter;

void fail(const char* msg) {
  while (true) { Serial.println(msg); delay(1000); }
}

void setup() {
  Serial.begin(115200);
  while (!Serial);                 // waits for viewer.py or a serial monitor

  static tflite::AllOpsResolver resolver;
  static tflite::MicroInterpreter interp(
      tflite::GetModel(model_data), resolver, arena, ARENA_SIZE);
  interpreter = &interp;

  if (interpreter->AllocateTensors() != kTfLiteOk) fail("AllocateTensors failed");
  if (!cam.begin(CAMERA_R320x240, CAMERA_GRAYSCALE, 30)) fail("camera init failed");
}

void loop() {
  if (cam.grabFrame(fb, 3000) != 0) {
    Serial.println("frame grab failed");
    return;
  }
  uint8_t* frame = fb.getBuffer();
  TfLiteTensor* in = interpreter->input(0);

  // centre-crop 320x240 to 240x240, then downscale to 96x96
  for (int y = 0; y < 96; y++) {
    for (int x = 0; x < 96; x++) {
      uint8_t p = frame[(y * 240 / 96) * 320 + 40 + (x * 240 / 96)];
      img[y * 96 + x] = p;
      in->data.int8[y * 96 + x] = (int8_t)(p - 128);
    }
  }

  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Invoke failed");
    return;
  }

  TfLiteTensor* out = interpreter->output(0);
  uint8_t best = 0;
  for (int i = 1; i < 19; i++) {
    if (out->data.int8[i] > out->data.int8[best]) best = i;
  }
  float score = (out->data.int8[best] - out->params.zero_point) * out->params.scale;

  // packet read by viewer.py
  Serial.write("IMG!", 4);
  Serial.write(best);
  Serial.write((uint8_t*)&score, 4);
  Serial.write(img, sizeof(img));
}