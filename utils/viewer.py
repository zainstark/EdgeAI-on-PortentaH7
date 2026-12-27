import argparse
import struct

import cv2
import numpy as np
import serial

SIZE = 96

CLASSES = [
    "call", "dislike", "fist", "four", "like",
    "mute", "no_gesture", "ok", "one", "palm",
    "peace", "peace_inverted", "rock", "stop", "stop_inverted",
    "three", "three2", "two_up", "two_up_inverted",
]


def main():
    parser = argparse.ArgumentParser(description="View Portenta camera frames and predictions.")
    parser.add_argument(
        "--port",
        default="/dev/ttyACM0",
        help="serial port connected to the board (default: /dev/ttyACM0)",
    )
    args = parser.parse_args()

    ser = serial.Serial(args.port, 115200, timeout=3)
    print("Waiting for frames... press q in the image window to quit.")

    try:
        while True:
            if not ser.read_until(b"IMG!").endswith(b"IMG!"):
                print("No data from the board")
                continue

            data = ser.read(5 + SIZE * SIZE)
            if len(data) < 5 + SIZE * SIZE:
                continue

            cls, score = struct.unpack("<Bf", data[:5])
            img = np.frombuffer(data[5:], np.uint8).reshape(SIZE, SIZE)
            name = CLASSES[cls] if cls < len(CLASSES) else "?"

            view = cv2.resize(img, (480, 480), interpolation=cv2.INTER_NEAREST)
            view = cv2.cvtColor(view, cv2.COLOR_GRAY2BGR)

            cv2.rectangle(view, (0, 0), (480, 45), (0, 0, 0), -1)
            cv2.putText(view, f"{name}  {score:.0%}", (10, 32),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 255, 0), 2)

            cv2.imshow("Portenta", view)
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
    except KeyboardInterrupt:
        pass
    finally:
        ser.close()
        cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
