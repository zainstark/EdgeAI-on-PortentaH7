import argparse
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(
        description="Convert a TensorFlow Lite model to a C++ byte-array header."
    )
    parser.add_argument(
        "--input",
        type=Path,
        default=Path("models/mnv2_050_int8.tflite"),
        help="Path to the .tflite model (default: models/mnv2_050_int8.tflite)",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=Path("include/models/mnv2_050_int8_data.h"),
        help=(
            "Path for the generated header "
            "(default: include/models/mnv2_050_int8_data.h)"
        ),
    )
    args = parser.parse_args()

    source = args.input if args.input.is_absolute() else PROJECT_ROOT / args.input
    output = args.output if args.output.is_absolute() else PROJECT_ROOT / args.output
    data = source.read_bytes()
    output.parent.mkdir(parents=True, exist_ok=True)

    with open(output, "w", encoding="ascii", newline="\n") as header:
        header.write("#pragma once\nalignas(16) const unsigned char model_data[] = {\n")
        for offset in range(0, len(data), 16):
            header.write(",".join(str(byte) for byte in data[offset : offset + 16]))
            header.write(",\n")
        header.write("};\n")


if __name__ == "__main__":
    main()
