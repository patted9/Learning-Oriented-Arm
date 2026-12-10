import struct
import sys
import matplotlib.pyplot as plt
import numpy as np
import serial

# --- STM32H7 UART settings ---
SERIAL_PORT = "COM3"  # Change this to the board's virtual COM port.
BAUD_RATE = 115200
MFCC_COUNT = 13

HEADER = b"\xaa\xbb"
FOOTER = b"\xcc\xdd"
PAYLOAD_SIZE = MFCC_COUNT * 4  # 13 little-endian float32 coefficients


def run_live_mfcc():
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1.0)
        print(f"Connected to STM32H7 on {SERIAL_PORT} @ {BAUD_RATE} baud.")
    except Exception as e:
        print(f"Error opening serial port: {e}")
        sys.exit(1)

    coefficients = np.arange(MFCC_COUNT)

    plt.ion()
    fig, ax = plt.subplots(figsize=(10, 5))
    (line,) = ax.plot(
        coefficients,
        np.zeros(MFCC_COUNT),
        color="cyan",
        marker="o",
        linewidth=1.5,
    )

    ax.set_facecolor("#121212")
    fig.patch.set_facecolor("#1e1e1e")
    ax.tick_params(colors="white")
    ax.xaxis.label.set_color("white")
    ax.yaxis.label.set_color("white")
    ax.title.set_color("white")

    ax.set_title("Live MFCC Coefficients (STM32H723 + INMP441)", fontsize=14)
    ax.set_xlabel("Coefficient index")
    ax.set_ylabel("MFCC value")
    ax.set_xlim(0, MFCC_COUNT - 1)
    ax.set_xticks(coefficients)
    ax.set_ylim(-100, 100)
    ax.grid(True, color="#333333", linestyle="--")

    buffer = bytearray()

    print("Streaming live MFCC data... Press Ctrl+C to stop.")
    frame_size = len(HEADER) + PAYLOAD_SIZE + len(FOOTER)

    try:
        while True:
            data = ser.read(ser.in_waiting or 1)
            if data:
                buffer.extend(data)

            while True:
                header_idx = buffer.find(HEADER)
                if header_idx == -1:
                    # Preserve a possible first byte of a split header.
                    keep = len(HEADER) - 1
                    if len(buffer) > keep:
                        del buffer[:-keep]
                    break

                if header_idx > 0:
                    del buffer[:header_idx]

                if len(buffer) < frame_size:
                    break

                payload_start = len(HEADER)
                payload_end = payload_start + PAYLOAD_SIZE
                footer_end = payload_end + len(FOOTER)

                if buffer[payload_end:footer_end] == FOOTER:
                    raw_payload = buffer[payload_start:payload_end]
                    mfcc_data = np.array(
                        struct.unpack(f"<{MFCC_COUNT}f", raw_payload)
                    )
                    line.set_ydata(mfcc_data)
                    fig.canvas.draw_idle()
                    fig.canvas.flush_events()
                    plt.pause(0.001)
                    del buffer[:footer_end]
                else:
                    # Resynchronize after a corrupt or misaligned frame.
                    del buffer[0]

    except KeyboardInterrupt:
        print("\nStopping MFCC visualization.")
    finally:
        ser.close()


if __name__ == "__main__":
    run_live_mfcc()
