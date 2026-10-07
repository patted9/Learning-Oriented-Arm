import struct
import sys
import matplotlib.pyplot as plt
import numpy as np
import serial

# --- Configuration Settings ---
SERIAL_PORT = "COM3"  # Update to your MSP432 LaunchPad COM port (e.g., 'COM3' or '/dev/ttyACM0')
BAUD_RATE = 115200
FFT_SIZE = 512
MAG_SIZE = FFT_SIZE // 2
SAMPLE_RATE = 16000  # 16 kHz sampling rate

HEADER = b"\xaa\xbb"
FOOTER = b"\xcc\xdd"
PAYLOAD_SIZE = MAG_SIZE * 4  # 4 bytes per float32


def run_live_fft():
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1.0)
        print(f"Connected to MSP432 on {SERIAL_PORT} @ {BAUD_RATE} baud.")
    except Exception as e:
        print(f"Error opening serial port: {e}")
        sys.exit(1)

    # Frequency axis vector (0 Hz to Nyquist frequency = 8 kHz)
    freqs = np.linspace(0, SAMPLE_RATE / 2, MAG_SIZE)

    # Setup interactive Matplotlib plot
    plt.ion()
    fig, ax = plt.subplots(figsize=(10, 5))
    (line,) = ax.plot(freqs, np.zeros(MAG_SIZE), color="cyan", linewidth=1.5)

    ax.set_facecolor("#121212")
    fig.patch.set_facecolor("#1e1e1e")
    ax.tick_params(colors="white")
    ax.xaxis.label.set_color("white")
    ax.yaxis.label.set_color("white")
    ax.title.set_color("white")

    ax.set_title("Real-Time Microphone FFT Spectrum (MSP432)", fontsize=14)
    ax.set_xlabel("Frequency (Hz)")
    ax.set_ylabel("Magnitude")
    ax.set_xlim(0, SAMPLE_RATE / 2)
    ax.set_ylim(0, 50)  # Adjust depending on input signal level
    ax.grid(True, color="#333333", linestyle="--")

    buffer = bytearray()

    print("Streaming live FFT data... Press Ctrl+C to stop.")

    try:
        while True:
            # Read incoming UART bytes into buffer
            data = ser.read(ser.in_waiting or 1)
            if data:
                buffer.extend(data)

            # Search for complete frame sync packet
            while len(buffer) >= (len(HEADER) + PAYLOAD_SIZE + len(FOOTER)):
                header_idx = buffer.find(HEADER)

                if header_idx == -1:
                    buffer.clear()
                    break

                # Frame alignment check
                if len(buffer) < header_idx + len(HEADER) + PAYLOAD_SIZE + len(
                    FOOTER
                ):
                    break  # Wait for full packet to arrive

                payload_start = header_idx + len(HEADER)
                payload_end = payload_start + PAYLOAD_SIZE
                footer_start = payload_end
                footer_end = footer_start + len(FOOTER)

                if buffer[footer_start:footer_end] == FOOTER:
                    # Unpack 32-bit floating point payload
                    raw_payload = buffer[payload_start:payload_end]
                    mag_data = np.array(
                        struct.unpack(f"<{MAG_SIZE}f", raw_payload)
                    )

                    # Update plot curve
                    line.set_ydata(mag_data)
                    fig.canvas.flush_events()

                    # Slide window past current packet
                    del buffer[:footer_end]
                else:
                    # Sync mismatch, advance by one byte to find next header
                    del buffer[: header_idx + 1]

    except KeyboardInterrupt:
        print("\nStopping audio stream visualization.")
    finally:
        ser.close()


if __name__ == "__main__":
    run_live_fft()