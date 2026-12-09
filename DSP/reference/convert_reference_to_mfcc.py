"""Calculate and plot MFCCs for the WAV files in DSP/reference."""

import re
import wave
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


REFERENCE_DIR = Path(__file__).resolve().parent
EXPORT_DIR = REFERENCE_DIR / "mfcc_export"

TARGET_SAMPLE_RATE = 15625
FRAME_SIZE = 512
HOP_SIZE = 512
MEL_BANDS = 26
MFCC_COUNT = 13
LOWER_MEL_FREQUENCY = 20.0
LOG_FLOOR = 1e-10

def load_wav_mono(path):
    with wave.open(str(path), "rb") as wav_file:
        if wav_file.getsampwidth() != 2:
            raise ValueError(f"{path.name}: expected 16-bit PCM audio")

        sample_rate = wav_file.getframerate()
        channels = wav_file.getnchannels()
        samples = np.frombuffer(wav_file.readframes(wav_file.getnframes()), dtype="<i2")

    if channels < 1 or samples.size % channels != 0:
        raise ValueError(f"{path.name}: invalid channel/sample layout")

    audio = samples.reshape(-1, channels).astype(np.float32).mean(axis=1) / 32768.0
    
    return resample_audio(audio, sample_rate, TARGET_SAMPLE_RATE)

def resample_audio(audio, source_rate, target_rate):
    if source_rate == target_rate:
        return audio.astype(np.float32, copy=False)
    
    if audio.size == 0:
        raise ValueError("Cannot resample an empty audio signal")

    output_count = int(round(audio.size * target_rate / source_rate))
    
    if output_count < 1:
        raise ValueError("Resampling produced no output samples")
    
    half_width = 48
    offsets = np.arange(-half_width, half_width + 1)
    window = np.kaiser(offsets.size, 8.6)
    cutoff = min(1.0, target_rate / source_rate)
    source_sample_per_output = source_rate / target_rate
    output = np.empty(output_count, dtype=np.float32)
    
    batch_size = 1024
    
    for start in range(0, output_count, batch_size):
        end = min(start + batch_size, output_count)
        output_indices = np.arange(start, end, dtype=np.float64)
        positions = output_indices * source_sample_per_output
        centres = np.floor(positions).astype(np.int64)
        source_indices = centres[:, None] + offsets[None, :]
        distances = positions[:, None] - source_indices
        
        weights = cutoff * np.sinc(cutoff * distances) * window[None, :]
        weight_sums = weights.sum(axis=1, keepdims=True)
        weights /= weight_sums
        
        clipped_indices = np.clip(source_indices, 0, audio.size - 1)
        output[start:end] = np.sum(audio[clipped_indices] * weights, axis=1)
        
    return output


def hz_to_mel(frequency):
    return 1125.0 * np.log1p(frequency / 700.0)


def mel_to_hz(mel):
    return 700.0 * np.expm1(mel / 1125.0)


def create_mel_filterbank():
    lower_mel = hz_to_mel(LOWER_MEL_FREQUENCY)
    upper_mel = hz_to_mel(TARGET_SAMPLE_RATE / 2.0)
    mel_points = np.linspace(lower_mel, upper_mel, MEL_BANDS + 2)
    frequencies = mel_to_hz(mel_points)
    bin_points = np.floor((FRAME_SIZE + 1) * frequencies / TARGET_SAMPLE_RATE).astype(int)

    filterbank = np.zeros((MEL_BANDS, FRAME_SIZE // 2 + 1), dtype=np.float32)
    
    for band in range(MEL_BANDS):
        left, centre, right = bin_points[band : band + 3]
        
        if not left < centre < right:
            raise ValueError("Mel filter has repeated FFT-bin boundaries")

        rising = np.arange(left, centre + 1)
        falling = np.arange(centre, right + 1)
        
        filterbank[band, rising] = (rising - left) / (centre - left)
        filterbank[band, falling] = (right - falling) / (right - centre)

    return filterbank

def create_dct_basis():
    mel_indices = np.arange(MEL_BANDS, dtype=np.float32)[None, :]
    coefficient_indices = np.arange(MFCC_COUNT, dtype=np.float32)[:, None]
    
    basis = np.cos(np.pi * (2.0 * mel_indices + 1.0) * coefficient_indices / (2.0 * MEL_BANDS)).astype(np.float32)
    
    basis[0] *= np.sqrt(1.0 / MEL_BANDS)
    basis[1:] *= np.sqrt(2.0 / MEL_BANDS)
    
    return basis

MEL_FILTERBANK = create_mel_filterbank()
DCT_BASIS = create_dct_basis()

def compute_mfcc(audio):
    if audio.size < FRAME_SIZE:
        raise ValueError(
            f"Audio must contain at least {FRAME_SIZE} samples at "
            f"{TARGET_SAMPLE_RATE} Hz."
        )

    starts = np.arange(0, audio.size - FRAME_SIZE + 1, HOP_SIZE)
    frames = audio[starts[:, None] + np.arange(FRAME_SIZE)]
    
    window = 0.5 * (1.0 - np.cos(2.0 * np.pi * np.arange(FRAME_SIZE) / FRAME_SIZE))
    spectrum = np.fft.rfft(frames * window, axis=1)
    power_spectrum = np.abs(spectrum) ** 2

    power_spectrum[:, 0] = 0.0
    power_spectrum[:, -1] = 0.0
    
    mel_power = power_spectrum @ MEL_FILTERBANK.T
    log_mel_power = np.log10(mel_power + LOG_FLOOR)
    mfcc = log_mel_power @ DCT_BASIS.T

    return mfcc.astype(np.float32)

def c_float_literal(value):
    text = format(float(value), ".9g")
    
    if "." not in text and "e" not in text.lower():
        text += ".0"
        
    return text + "f"

def export_c_header(wav_path, mfcc):
    EXPORT_DIR.mkdir(parents=True, exist_ok=True)
    
    prefix = re.sub(r"[^A-Z0-9]", "_", wav_path.stem.upper())
    array_name = prefix.lower() + "_mfcc"
    guard = prefix + "_MFCC_REFERENCE_H"
    output_path = EXPORT_DIR / (wav_path.stem + "_mfcc.h")
    
    if not np.isfinite(mfcc).all():
        raise ValueError(f"{wav_path.name}: MFCC data contains non-finite values")
    
    with output_path.open("w", encoding="ascii", newline="\n") as header:
        header.write(f"#ifndef {guard}\n#define {guard}\n\n")
        header.write(
            f"#define {prefix}_MFCC_SAMPLE_RATE_FREQUENCY "
            f"{TARGET_SAMPLE_RATE}U\n"
        )
        header.write(f"#define {prefix}_MFCC_FRAME_SIZE {FRAME_SIZE}U\n")
        header.write(f"#define {prefix}_MFCC_HOP_SIZE {HOP_SIZE}U\n")
        header.write(f"#define {prefix}_MFCC_MEL_BANDS {MEL_BANDS}U\n")
        header.write(f"#define {prefix}_MFCC_COEFF_COUNT {MFCC_COUNT}U\n")
        header.write(
            f"#define {prefix}_MFCC_FRAME_COUNT {mfcc.shape[0]}U\n\n"
        )
        header.write(
            f"static const float {array_name}"
            f"[{prefix}_MFCC_FRAME_COUNT]"
            f"[{prefix}_MFCC_COEFF_COUNT] = {{\n"
        )
        
        for frame in mfcc:
            values = ", ".join(c_float_literal(value) for value in frame)
            header.write(f"    {{{values}}},\n")
            
        header.write("};\n\n")
        header.write(f"#endif /* {guard} */\n")
        
    return output_path

def main():
    wav_files = sorted(REFERENCE_DIR.glob("*.wav"))
    if not wav_files:
        raise FileNotFoundError(f"No WAV files found in {REFERENCE_DIR}")

    results = []
    
    for wav_path in wav_files:
        audio = load_wav_mono(wav_path)
        mfcc = compute_mfcc(audio)
        
        if wav_path.stem.lower().startswith("loa_"):
            header_path = export_c_header(wav_path, mfcc)
            print(f"    Exported: {header_path}")
        
        results.append((wav_path.name, mfcc))
        
        print(
            f"{wav_path.name}: {mfcc.shape[0]} frames x "
            f"{mfcc.shape[1]} coefficients"
        )

    figure, axes = plt.subplots(len(results), 1, figsize=(10, 3 * len(results)), squeeze=False)
    
    for axis, (name, mfcc) in zip(axes[:, 0], results):
        duration = mfcc.shape[0] * HOP_SIZE / TARGET_SAMPLE_RATE
        image = axis.imshow(mfcc.T, origin="lower", aspect="auto", extent=(0, duration, -0.5, MFCC_COUNT - 0.5))
        axis.set_title(name)
        axis.set_xlabel("Time (seconds)")
        axis.set_ylabel("MFCC coefficient")
        axis.set_yticks(np.arange(MFCC_COUNT))
        figure.colorbar(image, ax=axis, label="Coefficient value")

    figure.tight_layout()
    plt.show()


if __name__ == "__main__":
    main()
