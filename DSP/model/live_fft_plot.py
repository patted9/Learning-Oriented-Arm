import struct
import sys
import matplotlib.pyplot as plt
import numpy as np
import serial

# --- Configuration Settings for STM32H7 ---
SERIAL_PORT = "COM3" # Change this to the correct port for your system
BAUD_RATE = 115200
FFT_SIZE = 512
MAG_SIZE = FFT_SIZE // 2  # 256 bins (since FFT_SIZE is 512, bins = 256)
SAMPLE_RATE = 15625  # Match your 16 kHz audio rate

HEADER = b"\xaa\xbb"
FOOTER = b"\xcc\xdd"
PAYLOAD_SIZE = MAG_SIZE * 4  # 256 * 4 = 1024 bytes


def run_live_fft():
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1.0)
        print(f"Connected to STM32H7 on {SERIAL_PORT} @ {BAUD_RATE} baud.")
    except Exception as e:
        print(f"Error opening serial port: {e}")
        sys.exit(1)

    freqs = np.arange(MAG_SIZE) * SAMPLE_RATE / FFT_SIZE

    plt.ion()
    fig, ax = plt.subplots(figsize=(10, 5))
    (line,) = ax.plot(freqs, np.zeros(MAG_SIZE), color="cyan", linewidth=1.5)

    ax.set_facecolor("#121212")
    fig.patch.set_facecolor("#1e1e1e")
    ax.tick_params(colors="white")
    ax.xaxis.label.set_color("white")
    ax.yaxis.label.set_color("white")
    ax.title.set_color("white")

    ax.set_title("Real-Time Audio Spectrum (STM32H723 + INMP441)", fontsize=14)
    ax.set_xlabel("Frequency (Hz)")
    ax.set_ylabel("Magnitude (dBFS)")
    ax.set_xlim(0, SAMPLE_RATE / 2)
    ax.set_ylim(-80, 20)  # Standard decibel scale range
    ax.grid(True, color="#333333", linestyle="--")

    buffer = bytearray()

    print("Streaming live FFT data... Press Ctrl+C to stop.")

    try:
        while True:
            data = ser.read(ser.in_waiting or 1)
            if data:
                buffer.extend(data)

            while len(buffer) >= (len(HEADER) + PAYLOAD_SIZE + len(FOOTER)):
                header_idx = buffer.find(HEADER)

                if header_idx == -1:
                    buffer.clear()
                    break

                if len(buffer) < header_idx + len(HEADER) + PAYLOAD_SIZE + len(FOOTER):
                    break

                payload_start = header_idx + len(HEADER)
                payload_end = payload_start + PAYLOAD_SIZE
                footer_start = payload_end
                footer_end = footer_start + len(FOOTER)

                if buffer[footer_start:footer_end] == FOOTER:
                    raw_payload = buffer[payload_start:payload_end]
                    mag_data = np.array(
                        struct.unpack(f"<{MAG_SIZE}f", raw_payload)
                    )

                    # Convert magnitude to Decibels (dBFS)
                    mag_db = 20 * np.log10(mag_data + 1e-6)
                    line.set_ydata(mag_db)

                    fig.canvas.flush_events()
                    del buffer[:footer_end]
                else:
                    del buffer[: header_idx + 1]

    except KeyboardInterrupt:
        print("\nStopping audio stream visualization.")
    finally:
        ser.close()


if __name__ == "__main__":
    run_live_fft()