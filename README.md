# Portenta gesture recognition

Real-time hand-gesture classification on an Arduino Portenta H7 using its
camera and TensorFlow Lite Micro. The current firmware uses one 96x96 grayscale,
int8 model with 19 gesture classes. Model metadata and conversion instructions
are in [models/README.md](models/README.md).

## Hardware and software

- Arduino Portenta H7, M7 core
- Compatible camera shield (the firmware initializes a 320x240 grayscale
  camera)
- PlatformIO Core CLI or the PlatformIO IDE extension for VS Code
- Python 3 and the packages in `requirements-viewer.txt` to display frames

PlatformIO installs the dependency declared in `platformio.ini` on the first
build.

## Build and upload

Run these commands from the project root:

```sh
pio run -e portenta_h7_m7
pio run -e portenta_h7_m7 -t upload
```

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

The source `.tflite` model is in `models/`; the generated C++ array used by the
firmware is in `include/models/`. Regenerate the current header with:

```sh
python utils/convert.py
```

The script also accepts `--input` and `--output` paths for other model files.
The firmware selects its model at compile time; this project does not yet
provide runtime selection or model-specific preprocessing for variants.

Before publishing, record the model's origin and exact redistribution terms in
[models/README.md](models/README.md). The root [MIT license](LICENSE) applies
only to the project's code and does not automatically license the model or
third-party dependencies.

## License

The project code is provided under the MIT License. Replace the copyright
holder placeholder in `LICENSE` before publishing. Model and dependency terms
are separate; see the model and dependency sources for their notices.