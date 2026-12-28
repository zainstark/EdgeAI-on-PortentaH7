# Portenta gesture recognition

Real-time hand-gesture classification on an Arduino Portenta H7 using its
camera and TensorFlow Lite Micro. The firmware supports four grayscale int8
models with 19 gesture classes and selects the model at compile time. Model
metadata and conversion instructions are in [models/README.md](models/README.md).

## Hardware and software

- Arduino Portenta H7, M7 core
- Compatible camera shield (the firmware initializes a 320x240 grayscale
  camera)
- PlatformIO Core CLI or the PlatformIO IDE extension for VS Code
- Python 3 and the packages in `requirements-viewer.txt` to display frames

PlatformIO installs the dependency declared in `platformio.ini` on the first
build.

## Build and upload

Run these commands from the project root. The default environment uses the
190x190 model:

```sh
pio run -e portenta_h7_m7
pio run -e portenta_h7_m7 -t upload
```

Choose another model by using its matching PlatformIO environment:

```sh
pio run -e portenta_h7_m7_96
pio run -e portenta_h7_m7_128
pio run -e portenta_h7_m7_190
pio run -e portenta_h7_m7_234
```

Add `-t upload` to any of these commands to upload that model. Each build
includes only its selected model. The firmware derives the model input shape
and quantization from its tensor metadata; the serial viewer preview remains
96x96 for every model. The 96x96 model uses the on-chip tensor arena; the
larger variants initialize the Portenta's external SDRAM and reserve 2 MiB for
the tensor arena.

To open a serial monitor instead of the Python viewer:

```sh
pio device monitor -e portenta_h7_m7
```

The firmware waits for a serial connection during startup. The viewer and
serial monitor cannot use the same port simultaneously.

## Python frame viewer

Create a virtual environment and install the viewer dependencies:

```sh
python -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements-viewer.txt
```

On Windows, activate with `.venv\Scripts\activate` instead. Start the viewer
using the board's serial port:

```sh
python utils/viewer.py --port /dev/ttyACM0
```

For example, use `COM3` on Windows or the appropriate `/dev/tty.*` device on
macOS. Press `q` in the image window to quit.

## Model files

The source `.tflite` models are in `models/`; the generated C++ arrays used by
the firmware are in `include/models/`. Regenerate the 96x96 header with:

```sh
python utils/convert.py
```

The script also accepts `--input` and `--output` paths for other model files.
The additional headers can be regenerated with:

```sh
python utils/convert.py --input models/mnv2_050_128_int8.tflite \
  --output include/models/mnv2_050_128_int8_data.h
python utils/convert.py --input models/mnv2_050_190_int8.tflite \
  --output include/models/mnv2_050_190_int8_data.h
python utils/convert.py --input models/mnv2_050_234_int8.tflite \
  --output include/models/mnv_050_234_int8.h
```

The firmware uses compile-time selection only; it does not load or switch
models at runtime.

Before publishing, record the model's origin and exact redistribution terms in
[models/README.md](models/README.md). The root [MIT license](LICENSE) applies
only to the project's code and does not automatically license the model or
third-party dependencies.

## License

The project code is provided under the MIT License. Replace the copyright
holder placeholder in `LICENSE` before publishing. Model and dependency terms
are separate; see the model and dependency sources for their notices.