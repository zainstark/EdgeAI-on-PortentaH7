# Models

Keep each TensorFlow Lite model here under a distinct, descriptive filename.
Generate its C++ header into `include/models/` with `utils/convert.py`; the
firmware includes exactly one selected model at compile time.

| Model | Input tensor | Input quantization | Output | Accuracy |
| --- | --- | --- | --- | --- |
| `mnv2_050_int8.tflite` | 96x96x1 grayscale | int8, scale 0.00784314, zero point -1 | 19 int8 classes | Not recorded |
| `mnv2_050_128_int8.tflite` | 128x128x1 grayscale | int8, scale 0.00784314, zero point -1 | 19 int8 classes | Not recorded |
| `mnv2_050_190_int8.tflite` | 190x190x1 grayscale | int8, scale 0.00784314, zero point -1 | 19 int8 classes | Not recorded |
| `mnv2_050_234_int8.tflite` | 234x234x1 grayscale | int8, scale 0.00784314, zero point -1 | 19 int8 classes | Not recorded |

The generated headers are checked in so PlatformIO can build without running
the conversion script. Regenerate a header after replacing or updating its
model:

```sh
python utils/convert.py \
  --input models/mnv2_050_int8.tflite \
  --output include/models/mnv2_050_int8_data.h
```

For each model added later, record its input dimensions and format, quantization,
class ordering, measured accuracy and evaluation dataset, source, and
redistribution terms. Model terms are separate from the project code license.
The firmware resizes the center-cropped camera frame to the selected input
dimensions and applies that model's input quantization. Select a model with the
matching PlatformIO environment (`portenta_h7_m7_96`, `portenta_h7_m7_128`,
`portenta_h7_m7_190`, or `portenta_h7_m7_234`); the default
`portenta_h7_m7` environment uses the 190x190 model. The 96x96 build uses the
on-chip tensor arena; larger variants initialize external SDRAM and use a 2 MiB
arena.
