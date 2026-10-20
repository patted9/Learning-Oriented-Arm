import os
import wave
import numpy as np

# --- Configuration ---
# Point to your source WAV file and desired output header path
script_dir = os.path.dirname(os.path.abspath(__file__))
wav_filename = os.path.join(script_dir, "confirmation_dj.wav")
header_filename = os.path.join(script_dir, "audio_sample.h")

def convert_wav():
    if not os.path.exists(wav_filename):
        print(f"Error: Could not find WAV file at {wav_filename}")
        return

    with wave.open(wav_filename, "rb") as wav_file:
        n_channels = wav_file.getnchannels()
        sample_width = wav_file.getsampwidth()
        frame_rate = wav_file.getframerate()
        n_frames = wav_file.getnframes()
        
        print(f"Reading WAV: {n_channels} channel(s), {sample_width*8}-bit, {frame_rate} Hz, {n_frames} frames")
        
        if n_channels != 1:
            print("Warning: Audio is not Mono! The script will take only the first channel or mix down if needed.")
            
        raw_bytes = wav_file.readframes(n_frames)
        
    # Convert bytes to numpy array based on sample width
    if sample_width == 2:
        samples = np.frombuffer(raw_bytes, dtype=np.int16)
    elif sample_width == 1:
        # Convert 8-bit unsigned to 16-bit signed
        samples = (np.frombuffer(raw_bytes, dtype=np.uint8).astype(np.float32) - 128) * 256
        samples = samples.astype(np.int16)
    elif sample_width == 3:
        # Handle 24-bit PCM packed bytes if necessary
        byte_array = np.frombuffer(raw_bytes, dtype=np.byte)
        # Reshape to 3 bytes per sample and pad to 4 bytes/32-bit int
        padded = np.zeros(n_frames * 4, dtype=np.byte)
        padded[1::4] = byte_array[0::3]
        padded[2::4] = byte_array[1::3]
        padded[3::4] = byte_array[2::3]
        samples = (np.frombuffer(padded.tobytes(), dtype=np.int32) >> 16).astype(np.int16)
    else:
        raise ValueError(f"Unsupported sample width: {sample_width} bytes")

    # Optional: Normalize audio amplitude to prevent clipping or excessive quietness
    max_val = np.max(np.abs(samples))
    if max_val > 0:
        # Scale to 90% of max 16-bit integer range to leave headroom
        samples = (samples.astype(np.float32) / max_val * 32767 * 0.9).astype(np.int16)

    # Write out the C Header file
    with open(header_filename, "w") as f:
        f.write("#ifndef AUDIO_SAMPLE_H\n#define AUDIO_SAMPLE_H\n\n")
        f.write("#include <stdint.h>\n\n")
        f.write(f"#define AUDIO_SAMPLE_RATE {frame_rate}\n")
        f.write(f"#define AUDIO_SAMPLE_COUNT {len(samples)}\n\n")
        f.write("const int16_t confirmation_audio_data[] = {\n    ")
        
        for i, sample in enumerate(samples):
            f.write(f"{sample}, ")
            if (i + 1) % 12 == 0:
                f.write("\n    ")
                
        f.write("\n};\n\n#endif // AUDIO_SAMPLE_H\n")

    print(f"Successfully generated {header_filename}")
    print(f"Total Samples: {len(samples)} | Size in Flash: {len(samples)*2 / 1024:.2f} KB")

if __name__ == "__main__":
    convert_wav()