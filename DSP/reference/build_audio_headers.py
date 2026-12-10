"""Unified audio pipeline for STM32H7 reference assets.

Walks subfolders under the script directory (skipping export/staging folders),
converts every supported audio file into a normalized 16 kHz, mono, 16-bit PCM
WAV intermediate, and exports C header files into `./export`:
- Files inside folders named `confirmation` or `out_of_range` -> playback PCM
  `int16_t` header files (`<folder>_<stem>_audio.h`).
- Files inside folders starting with `loa` (case-insensitive, e.g. `loa_grab`,
  `loa_release`) -> MFCC float feature header files (`<folder>_<stem>_mfcc.h`).
"""

import argparse
import re
import wave
from pathlib import Path
import numpy as np
import shutil
import subprocess

try:
    import librosa
    import soundfile as sf
    HAS_LIBROSA_SF = True
except ImportError:
    HAS_LIBROSA_SF = False


BASE_DIR = Path(__file__).resolve().parent
EXPORT_DIR = BASE_DIR.parent / "include" / "Inc"
STAGING_WAV_DIR = BASE_DIR / ".wav_staging"

SKIP_DIR_NAMES = {"export", "exports", "mfcc_export", ".wav_staging", "__pycache__", ".git"}
SUPPORTED_AUDIO_EXTS = {".wav", ".mp3", ".m4a", ".aac", ".ogg", ".flac", ".wma"}

PLAYBACK_FOLDERS = {"confirmation", "out_of_range"}

# Standardized WAV & Playback parameters
WAV_SAMPLE_RATE = 15625  # 16 kHz audio rate
WAV_CHANNELS = 1
NORMALIZE_PLAYBACK = True
PLAYBACK_HEADROOM = 0.9

# MFCC extraction parameters
FRAME_SIZE = 512
HOP_SIZE = 512
MEL_BANDS = 26
MFCC_COUNT = 13
LOWER_MEL_FREQUENCY = 20.0
LOG_FLOOR = 1e-10


def sanitize_c_identifier(name: str) -> str:
    ident = re.sub(r"[^A-Za-z0-9_]", "_", name)
    ident = re.sub(r"_+", "_", ident).strip("_")
    if not ident:
        ident = "asset"
    if ident[0].isdigit():
        ident = f"a_{ident}"
    return ident


def resample_audio_sinc(audio: np.ndarray, source_rate: int, target_rate: int) -> np.ndarray:
    if source_rate == target_rate:
        return audio.astype(np.float32, copy=False)
    if audio.size == 0:
        raise ValueError("Cannot resample an empty audio signal")

    output_count = max(1, int(round(audio.size * target_rate / source_rate)))
    half_width = 48
    offsets = np.arange(-half_width, half_width + 1)
    window = np.kaiser(offsets.size, 8.6)
    cutoff = min(1.0, target_rate / source_rate)
    ratio = source_rate / target_rate
    output = np.empty(output_count, dtype=np.float32)

    batch_size = 1024
    for start in range(0, output_count, batch_size):
        end = min(start + batch_size, output_count)
        indices = np.arange(start, end, dtype=np.float64)
        positions = indices * ratio
        centres = np.floor(positions).astype(np.int64)
        src_idx = centres[:, None] + offsets[None, :]
        distances = positions[:, None] - src_idx
        weights = cutoff * np.sinc(cutoff * distances) * window[None, :]
        weights /= weights.sum(axis=1, keepdims=True)
        clipped = np.clip(src_idx, 0, audio.size - 1)
        output[start:end] = np.sum(audio[clipped] * weights, axis=1)

    return output

def load_compressed_audio_with_ffmpeg(path: Path, target_sr: int) -> np.ndarray:
    ffmpeg = shutil.which("ffmpeg")
    if ffmpeg is None:
        raise RuntimeError(
            f"FFmpeg is required to decode '{path.name}'. "
            "Install FFmpeg and add its bin directory to PATH."
        )

    result = subprocess.run(
        [
            ffmpeg,
            "-nostdin",
            "-v", "error",
            "-i", str(path),
            "-vn",
            "-ac", "1",
            "-ar", str(target_sr),
            "-f", "f32le",
            "-acodec", "pcm_f32le",
            "pipe:1",
        ],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )

    if result.returncode != 0:
        details = result.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"FFmpeg could not decode '{path.name}': {details}")

    audio = np.frombuffer(result.stdout, dtype="<f4").copy()
    if audio.size == 0:
        raise ValueError(f"{path.name}: FFmpeg produced no audio samples")
    if not np.isfinite(audio).all():
        raise ValueError(f"{path.name}: decoded audio contains non-finite samples")

    return audio


def load_any_audio_mono_float(path: Path, target_sr: int) -> np.ndarray:
    if path.suffix.lower() != ".wav":
        librosa_error = None

        if HAS_LIBROSA_SF:
            try:
                data, _ = librosa.load(
                    str(path),
                    sr=target_sr,
                    mono=(WAV_CHANNELS == 1),
                    res_type="soxr_hq",
                )
                return np.asarray(data, dtype=np.float32)
            except Exception as exc:
                librosa_error = exc

        try:
            return load_compressed_audio_with_ffmpeg(path, target_sr)
        except RuntimeError as ffmpeg_error:
            if librosa_error is not None:
                raise RuntimeError(
                    f"Could not decode '{path.name}'. "
                    f"librosa failed: {librosa_error}. "
                    f"FFmpeg fallback failed: {ffmpeg_error}"
                ) from librosa_error
            raise

    with wave.open(str(path), "rb") as wf:
        n_channels = wf.getnchannels()
        sampwidth = wf.getsampwidth()
        framerate = wf.getframerate()
        n_frames = wf.getnframes()
        raw = wf.readframes(n_frames)

    if n_channels < 1 or n_frames < 1:
        raise ValueError(f"{path.name}: empty or invalid WAV file")

    if sampwidth == 2:
        samples = np.frombuffer(raw, dtype="<i2").astype(np.float32) / 32768.0
    elif sampwidth == 1:
        samples = (
            np.frombuffer(raw, dtype=np.uint8).astype(np.float32) - 128.0
        ) / 128.0
    elif sampwidth == 3:
        b = np.frombuffer(raw, dtype=np.uint8)
        padded = np.zeros(b.size // 3 * 4, dtype=np.uint8)
        padded[1::4] = b[0::3]
        padded[2::4] = b[1::3]
        padded[3::4] = b[2::3]
        samples = (
            np.frombuffer(padded.tobytes(), dtype="<i4") >> 8
        ).astype(np.float32) / 8388608.0
    else:
        raise ValueError(
            f"{path.name}: unsupported sample width ({sampwidth} bytes)"
        )

    if samples.size % n_channels != 0:
        raise ValueError(f"{path.name}: sample count not divisible by channel count")

    mono = samples.reshape(-1, n_channels).mean(axis=1).astype(np.float32)
    return resample_audio_sinc(mono, framerate, target_sr)


def write_standard_wav(audio_float: np.ndarray, out_wav: Path, sample_rate: int = WAV_SAMPLE_RATE) -> Path:
    out_wav.parent.mkdir(parents=True, exist_ok=True)
    clipped = np.clip(audio_float, -1.0, 1.0)
    pcm16 = np.round(clipped * 32767.0).astype("<i2")

    if HAS_LIBROSA_SF:
        sf.write(str(out_wav), pcm16, sample_rate, subtype="PCM_16", format="WAV")
    else:
        with wave.open(str(out_wav), "wb") as wf:
            wf.setnchannels(1)
            wf.setsampwidth(2)
            wf.setframerate(sample_rate)
            wf.writeframes(pcm16.tobytes())

    return out_wav


def read_pcm16_wav(wav_path: Path) -> tuple[np.ndarray, int]:
    with wave.open(str(wav_path), "rb") as wf:
        if wf.getsampwidth() != 2 or wf.getnchannels() != 1:
            raise ValueError(f"{wav_path.name}: expected mono 16-bit PCM WAV")
        sr = wf.getframerate()
        n_frames = wf.getnframes()
        samples = np.frombuffer(wf.readframes(n_frames), dtype="<i2").copy()
    return samples, sr


def hz_to_mel(freq: float) -> float:
    return 1125.0 * np.log1p(freq / 700.0)


def mel_to_hz(mel: float) -> float:
    return 700.0 * np.expm1(mel / 1125.0)


def build_mel_filterbank(sample_rate: int, frame_size: int, mel_bands: int, lower_hz: float) -> np.ndarray:
    mel_low = hz_to_mel(lower_hz)
    mel_high = hz_to_mel(sample_rate / 2.0)
    mel_pts = np.linspace(mel_low, mel_high, mel_bands + 2)
    hz_pts = np.array([mel_to_hz(m) for m in mel_pts], dtype=np.float64)
    bins = np.floor((frame_size + 1) * hz_pts / sample_rate).astype(int)

    n_fft_bins = frame_size // 2 + 1
    fb = np.zeros((mel_bands, n_fft_bins), dtype=np.float32)

    for band in range(mel_bands):
        left, center, right = bins[band], bins[band + 1], bins[band + 2]
        if not (left < center < right):
            right = min(n_fft_bins - 1, max(right, center + 1))
            center = min(right - 1, max(center, left + 1))
            if not (left < center < right):
                raise ValueError(f"Mel band {band} could not form valid FFT bin indices ({left}, {center}, {right})")

        for k in range(left, center + 1):
            fb[band, k] = (k - left) / float(center - left)
        for k in range(center, right + 1):
            fb[band, k] = (right - k) / float(right - center)

    return fb


def build_dct_basis(mel_bands: int, coeff_count: int) -> np.ndarray:
    m_idx = np.arange(mel_bands, dtype=np.float32)[None, :]
    c_idx = np.arange(coeff_count, dtype=np.float32)[:, None]
    basis = np.cos(np.pi * (2.0 * m_idx + 1.0) * c_idx / (2.0 * mel_bands)).astype(np.float32)
    basis[0] *= np.sqrt(1.0 / mel_bands)
    basis[1:] *= np.sqrt(2.0 / mel_bands)
    return basis


MEL_FB = build_mel_filterbank(WAV_SAMPLE_RATE, FRAME_SIZE, MEL_BANDS, LOWER_MEL_FREQUENCY)
DCT_BASIS = build_dct_basis(MEL_BANDS, MFCC_COUNT)


def extract_mfcc(pcm16: np.ndarray, sample_rate: int) -> np.ndarray:
    audio = pcm16.astype(np.float32) / 32768.0
    if audio.size < FRAME_SIZE:
        pad_len = FRAME_SIZE - audio.size
        audio = np.pad(audio, (0, pad_len), mode="constant")

    starts = np.arange(0, audio.size - FRAME_SIZE + 1, HOP_SIZE)
    frames = audio[starts[:, None] + np.arange(FRAME_SIZE)]
    hann = 0.5 * (1.0 - np.cos(2.0 * np.pi * np.arange(FRAME_SIZE) / FRAME_SIZE))
    spectrum = np.fft.rfft(frames * hann, axis=1)
    power = np.abs(spectrum) ** 2
    power[:, 0] = 0.0
    power[:, -1] = 0.0

    mel_energy = power @ MEL_FB.T
    log_mel = np.log10(mel_energy + LOG_FLOOR)
    mfcc = (log_mel @ DCT_BASIS.T).astype(np.float32)

    if not np.isfinite(mfcc).all():
        raise ValueError("Extracted MFCC contains non-finite values")
    return mfcc


def c_float(val: float) -> str:
    txt = format(float(val), ".9g")
    if "." not in txt and "e" not in txt.lower():
        txt += ".0"
    return txt + "f"


def export_playback_header(rel_id: str, pcm16: np.ndarray, sample_rate: int, out_dir: Path) -> Path:
    out_dir.mkdir(parents=True, exist_ok=True)
    samples = pcm16.astype(np.int16, copy=True)

    if NORMALIZE_PLAYBACK and samples.size > 0:
        peak = float(np.max(np.abs(samples)))
        if peak > 0.0:
            scale = (32767.0 * PLAYBACK_HEADROOM) / peak
            samples = np.clip(np.round(samples.astype(np.float32) * scale), -32768, 32767).astype(np.int16)

    ident = sanitize_c_identifier(rel_id)
    upper = ident.upper()
    guard = f"{upper}_AUDIO_H"
    out_path = out_dir / f"{ident}_audio.h"

    with out_path.open("w", encoding="ascii", newline="\n") as f:
        f.write(f"#ifndef {guard}\n#define {guard}\n\n")
        f.write("#include <stdint.h>\n\n")
        f.write(f"#define {upper}_SAMPLE_RATE {sample_rate}U\n")
        f.write(f"#define {upper}_SAMPLE_COUNT {samples.size}U\n\n")
        f.write(f"static const int16_t {ident}_audio_data[{upper}_SAMPLE_COUNT] = {{\n    ")
        for idx, s in enumerate(samples):
            f.write(f"{int(s)}, ")
            if (idx + 1) % 12 == 0 and (idx + 1) < samples.size:
                f.write("\n    ")
        f.write("\n};\n\n")
        f.write(f"#endif /* {guard} */\n")

    return out_path


def export_mfcc_group_header(
    command_id: str,
    templates: list[tuple[str, np.ndarray]],
    sample_rate: int,
    out_dir: Path,
) -> Path:
    if not templates:
        raise ValueError(f"{command_id}: no MFCC templates to export")

    ident = sanitize_c_identifier(command_id.lower())
    upper = ident.upper()
    guard = f"{upper}_MFCC_H"
    template_type = f"{ident}_mfcc_template_t"
    out_path = out_dir / f"{ident}_mfcc.h"

    for source_name, mfcc in templates:
        if mfcc.ndim != 2 or mfcc.shape[0] == 0 or mfcc.shape[1] != MFCC_COUNT:
            raise ValueError(
                f"{source_name}: expected a non-empty MFCC matrix "
                f"with {MFCC_COUNT} coefficients per frame"
            )

    with out_path.open("w", encoding="ascii", newline="\n") as f:
        f.write(f"#ifndef {guard}\n#define {guard}\n\n")
        f.write("#include <stdint.h>\n\n")
        f.write(f"#define {upper}_MFCC_SAMPLE_RATE_HZ {sample_rate}U\n")
        f.write(f"#define {upper}_MFCC_FRAME_SIZE {FRAME_SIZE}U\n")
        f.write(f"#define {upper}_MFCC_HOP_SIZE {HOP_SIZE}U\n")
        f.write(f"#define {upper}_MFCC_MEL_BANDS {MEL_BANDS}U\n")
        f.write(f"#define {upper}_MFCC_COEFF_COUNT {MFCC_COUNT}U\n")
        f.write(f"#define {upper}_MFCC_TEMPLATE_COUNT {len(templates)}U\n\n")

        f.write(f"typedef struct {{\n")
        f.write(f"    const float (*frames)[{upper}_MFCC_COEFF_COUNT];\n")
        f.write("    uint32_t frame_count;\n")
        f.write("    const char *source_id;\n")
        f.write(f"}} {template_type};\n\n")

        array_names = []
        for index, (source_name, mfcc) in enumerate(templates):
            array_name = f"{ident}_template_{index}_mfcc"
            array_names.append(array_name)
            frame_count = int(mfcc.shape[0])

            f.write(
                f"static const float {array_name}"
                f"[{frame_count}][{upper}_MFCC_COEFF_COUNT] = {{\n"
            )
            for row in mfcc:
                values = ", ".join(c_float(value) for value in row)
                f.write(f"    {{{values}}},\n")
            f.write("};\n\n")

        f.write(
            f"static const {template_type} {ident}_mfcc_templates"
            f"[{upper}_MFCC_TEMPLATE_COUNT] = {{\n"
        )
        for (source_name, mfcc), array_name in zip(templates, array_names):
            source_id = sanitize_c_identifier(source_name).lower()
            f.write(
                f'    {{{array_name}, {int(mfcc.shape[0])}U, "{source_id}"}},\n'
            )
        f.write("};\n\n")
        f.write(f"#endif /* {guard} */\n")

    return out_path


def classify_target_folder(rel_parts: tuple[str, ...]) -> str | None:
    """Return 'playback', 'mfcc', or None for an unrecognized audio file."""
    parent_parts = [part.lower() for part in rel_parts[:-1]]

    if any(part in PLAYBACK_FOLDERS for part in parent_parts):
        return "playback"

    filename_stem = Path(rel_parts[-1]).stem.lower()
    if any(part.startswith("loa") for part in parent_parts) or filename_stem.startswith("loa"):
        return "mfcc"

    return None


def command_id_for_path(rel_path: Path) -> str:
    for part in reversed(rel_path.parts[:-1]):
        if part.lower().startswith("loa"):
            return sanitize_c_identifier(part.lower())

    filename_parts = rel_path.stem.lower().split("_")
    if len(filename_parts) >= 2 and filename_parts[0] == "loa":
        return sanitize_c_identifier("_".join(filename_parts[:2]))

    raise ValueError(
        f"{rel_path}: cannot determine command name; use an 'loa_<command>' "
        "folder or filename"
    )


def discover_audio_files(base_dir: Path) -> list[Path]:
    discovered: list[Path] = []
    for path in sorted(base_dir.rglob("*")):
        if not path.is_file():
            continue
        rel_parts = path.relative_to(base_dir).parts
        if len(rel_parts) < 2:
            continue
        if any(p.lower() in SKIP_DIR_NAMES or p.lower().startswith("export") for p in rel_parts[:-1]):
            continue
        if path.suffix.lower() in SUPPORTED_AUDIO_EXTS:
            discovered.append(path)
    return discovered


def process_all(
    base_dir: Path,
    export_dir: Path,
    staging_dir: Path,
    keep_wavs: bool = True,
) -> None:
    audio_files = discover_audio_files(base_dir)
    if not audio_files:
        print(f"No audio files found in subfolders under '{base_dir}' (excluding export folders).")
        return

    print(
        f"Found {len(audio_files)} audio file(s). "
        f"Normalizing to {WAV_SAMPLE_RATE} Hz mono 16-bit WAV..."
    )

    exported_count = 0
    mfcc_groups: dict[str, list[tuple[str, np.ndarray]]] = {}

    for src_path in audio_files:
        rel_path = src_path.relative_to(base_dir)
        category = classify_target_folder(rel_path.parts)
        if category is None:
            print(f"[SKIP] {rel_path} (not in a playback or LOA command folder)")
            continue

        staged_wav = staging_dir / rel_path.with_suffix(".wav")
        mono_float = load_any_audio_mono_float(src_path, WAV_SAMPLE_RATE)
        write_standard_wav(mono_float, staged_wav, WAV_SAMPLE_RATE)

        pcm16, sample_rate = read_pcm16_wav(staged_wav)
        rel_no_ext = str(rel_path.with_suffix(""))

        if category == "playback":
            out_header = export_playback_header(
                rel_no_ext, pcm16, sample_rate, export_dir
            )
            print(f"[PLAYBACK -> .H] {rel_path} => {out_header}")
            exported_count += 1
        else:
            command_id = command_id_for_path(rel_path)
            mfcc = extract_mfcc(pcm16, sample_rate)
            mfcc_groups.setdefault(command_id, []).append((src_path.stem, mfcc))
            print(
                f"[MFCC] {rel_path} ({mfcc.shape[0]} frames) "
                f"queued for {command_id}"
            )

        if not keep_wavs and staged_wav.exists():
            staged_wav.unlink()

    for command_id, templates in sorted(mfcc_groups.items()):
        out_header = export_mfcc_group_header(
            command_id,
            templates,
            WAV_SAMPLE_RATE,
            export_dir,
        )
        print(
            f"[MFCC GROUP -> .H] {command_id}: "
            f"{len(templates)} template(s) => {out_header}"
        )
        exported_count += 1

    print(f"Complete. Exported {exported_count} header file(s) to '{export_dir}'.")


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Convert subfolder audio to 16kHz mono WAV and export playback or MFCC C headers."
    )
    parser.add_argument(
        "--base-dir",
        type=Path,
        default=BASE_DIR,
        help="Root directory containing audio subfolders (default: script directory)",
    )
    parser.add_argument(
        "--export-dir",
        type=Path,
        default=EXPORT_DIR,
        help="Output folder for generated .h files (default: DSP/include/Inc)",
    )
    parser.add_argument(
        "--wav-dir",
        type=Path,
        default=STAGING_WAV_DIR,
        help="Folder to store intermediate 16kHz mono 16-bit WAV files (default: ./.wav_staging)",
    )
    parser.add_argument(
        "--no-keep-wavs",
        action="store_true",
        help="Delete intermediate normalized WAV files after header generation",
    )
    args = parser.parse_args()
    process_all(args.base_dir, args.export_dir, args.wav_dir, keep_wavs=not args.no_keep_wavs)


if __name__ == "__main__":
    main()
