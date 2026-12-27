# Models

Keep each TensorFlow Lite model here under a distinct, descriptive filename.
Generate its C++ header into `include/models/` with `utils/convert.py`; the
firmware currently includes one model at compile time.

| Model | Input | Quantization | Classes | Accuracy |
| --- | --- | --- | --- | --- |
| `mnv2_050_int8.tflite` | 96x96 grayscale | int8 | 19 gesture classes | Not recorded |

The generated header is checked in so PlatformIO can build without running the
conversion script. Regenerate it after replacing or updating the model:

```sh
python utils/convert.py \
  --input models/mnv2_050_int8.tflite \
  --output include/models/mnv2_050_int8_data.h
```

For each model added later, record its input dimensions and format, quantization,
class ordering, measured accuracy and evaluation dataset, source, and
redistribution terms. Model terms are separate from the project code license.
When selecting a model with a different input size or preprocessing, update the
firmware input preparation and output interpretation as well as the include.
