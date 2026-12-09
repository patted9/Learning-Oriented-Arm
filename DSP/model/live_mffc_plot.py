import struct
import sys
import matplotlib.pyplot as plt
import numpy as np
import serial

# --- Configuration Settings for STM32H7 ---
SERIAL_PORT = "COM3" # Change this to the correct port for your system
BAUD_RATE = 115200
SAMPLE_RATE = 15625  # Match your 16 kHz audio rate

FFT_SIZE = 512
MAG_BINS = FFT_SIZE // 2
MEL_BANDS = 26
MFCC_COUNT = 13
HISTORY_FRAMES = 100
LOWER_MEL_HZ = 20.0
LOG_FLOOR = 1e-10

HEADER = b"\xaa\xbb"
FOOTER = b"\xcc\xdd"
PAYLOAD_BYTES = MFCC_COUNT * 4
PACKET_BYTES = len(HEADER) + PAYLOAD_BYTES + len(FOOTER)
SPECTRUM_BINS = FFT_SIZE // 2 + 1

def hz_to_mel(frequency):
    return 1125.0 * np.log1p(frequency / 700.0)


def mel_to_hz(mel):
    return 700.0 * np.expm1(mel / 1125.0)


def build_mel_filterbank():
    lower_mel = hz_to_mel(LOWER_MEL_HZ)
    upper_mel = hz_to_mel(SAMPLE_RATE / 2.0)
    mel_points = np.linspace(lower_mel, upper_mel, MEL_BANDS + 2)
    frequencies = mel_to_hz(mel_points)
    bin_points = np.floor(
        (FFT_SIZE + 1) * frequencies / SAMPLE_RATE
    ).astype(int)

    filterbank = np.zeros((MEL_BANDS, SPECTRUM_BINS), dtype=np.float32)

    for band in range(MEL_BANDS):
        left, center, right = bin_points[band : band + 3]

        if not left < center < right:
            raise ValueError("Mel filter has repeated FFT-bin boundaries")

        rising = np.arange(left, center + 1)
        falling = np.arange(center, right + 1)

        filterbank[band, rising] = (rising - left) / (center - left)
        filterbank[band, falling] = (right - falling) / (right - center)

    return filterbank


def build_dct_basis():
    mel_indices = np.arange(MEL_BANDS, dtype=np.float32)[None, :]
    coefficient_indices = np.arange(MFCC_COUNT, dtype=np.float32)[:, None]

    basis = np.cos(
        np.pi
        * (2.0 * mel_indices + 1.0)
        * coefficient_indices
        / (2.0 * MEL_BANDS)
    ).astype(np.float32)

    basis[0] *= np.sqrt(1.0 / MEL_BANDS)
    basis[1:] *= np.sqrt(2.0 / MEL_BANDS)
    return basis


MEL_FILTERBANK = build_mel_filterbank()
DCT_BASIS = build_dct_basis()


def calculate_mfcc(magnitudes):
    if magnitudes.size != MAG_BINS:
        raise ValueError(f"Expected {MAG_BINS} FFT magnitudes")

    # The STM32 sends bins 0–255; the Nyquist bin (256) is not in its packet.
    power_spectrum = np.zeros(SPECTRUM_BINS, dtype=np.float32)
    power_spectrum[:MAG_BINS] = magnitudes * magnitudes

    mel_power = MEL_FILTERBANK @ power_spectrum
    log_mel_power = np.log10(mel_power + LOG_FLOOR)

    return DCT_BASIS @ log_mel_power


def get_next_mfcc(buffer):
    while True:
        header_index = buffer.find(HEADER)

        if header_index < 0:
            # Keep a possible first header byte if it arrived at the end of a read.
            if buffer.endswith(HEADER[:1]):
                del buffer[:-1]
            else:
                buffer.clear()
            return None

        if header_index > 0:
            del buffer[:header_index]

        if len(buffer) < PACKET_BYTES:
            return None

        footer_start = len(HEADER) + PAYLOAD_BYTES
        footer_end = footer_start + len(FOOTER)

        if buffer[footer_start:footer_end] != FOOTER:
            # Drop one byte and search again in case the stream lost alignment.
            del buffer[0]
            continue

        coeff = np.frombuffer(
            buffer, dtype="<f4", count=MFCC_COUNT, offset=len(HEADER)
        ).copy()

        del buffer[:PACKET_BYTES]

        if not np.all(np.isfinite(coeff)):
            continue

        return coeff

def run_live_mfcc():
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=0.05)
    except serial.SerialException as error:
        raise SystemExit(
            f"Could not open {SERIAL_PORT} at {BAUD_RATE} baud: {error}"
        ) from error

    buffer = bytearray()
    history = np.zeros((MFCC_COUNT, HISTORY_FRAMES), dtype=np.float32)

    plt.ion()
    figure, axis = plt.subplots(figsize=(10, 5))
    image = axis.imshow(
        history,
        origin="lower",
        aspect="auto",
        interpolation="nearest",
        extent=(-HISTORY_FRAMES + 1, 0, -0.5, MFCC_COUNT - 0.5),
        cmap="magma",
    )

    axis.set_title("Live MFCCs (STM32H723 + INMP441)")
    axis.set_xlabel("Recent frames (newest at right)")
    axis.set_ylabel("MFCC coefficient")
    axis.set_yticks(np.arange(MFCC_COUNT))
    axis.set_xlim(-HISTORY_FRAMES + 1, 0)
    figure.colorbar(image, ax=axis, label="Coefficient value")
    figure.tight_layout()
    plt.show(block=False)

    print(
        f"Connected to {SERIAL_PORT} at {BAUD_RATE} baud. "
        "Streaming MFCCs; press Ctrl+C to stop."
    )

    try:
        while plt.fignum_exists(figure.number):
            data = ser.read(ser.in_waiting or 1)
            if data:
                buffer.extend(data)

            while True:
                coeff = get_next_mfcc(buffer)
                if coeff is None:
                    break

                history[:, :-1] = history[:, 1:]
                history[:, -1] = coeff
                image.set_data(history)

                low, high = np.percentile(history, (5, 95))
                if high <= low:
                    high = low + 1.0
                image.set_clim(low, high)

                figure.canvas.draw_idle()

            # Keep the plot responsive even when no complete packet has arrived.
            plt.pause(0.001)

    except KeyboardInterrupt:
        print("\nStopping MFCC visualization.")
    finally:
        ser.close()


if __name__ == "__main__":
    run_live_mfcc()