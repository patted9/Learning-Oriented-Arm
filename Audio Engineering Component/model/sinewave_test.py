import numpy as np
import matplotlib.pyplot as plt

# 1. Audio Sample
# Raw PCM audio is just a 1D array of numbers representing air pressure over time
# (e.g., 16,000 numbers per second).

sample_rate = 16000
duration = 1
audio_length = sample_rate * duration

t = np.linspace(0, duration, int(audio_length), endpoint=False)

# Generate an example audio sample

audio_sample = 0.5 * np.sin(2 * np.pi * 440 * t) + 0.3 * np.sin(2 * np.pi * 880 * t) + 0.2 * np.sin(2 * np.pi * 1760 * t)
noise = 0.0 * np.random.normal(size=audio_sample.shape)

audio_pcm = audio_sample + noise

print(f"Total samples collected: {len(audio_pcm)}")

# 2. Framing & Windowing
# Microcontrollers can't process a full 3-second recording all at once. We cut the
# audio into overlapping 30ms "frames" and smooth the edges using a Hann/Hamming
# Window so abrupt cuts don't introduce artificial noise.

overlap = 50 / 100  # 50% overlap
frame_length = int(sample_rate * 0.03)  # 30ms frames

hop_length = int(frame_length * overlap)

# Create first frame from the audio signal
frame_1 = audio_pcm[0:frame_length]

# Apply Hann window to the first frame
hann_window = overlap * (1 - np.cos(2 * np.pi * np.arange(frame_length) / (frame_length - 1)))
frame_1_windowed = frame_1 * hann_window

# 3. FFT Spectrum
# The FFT converts a time-domain frame into its frequency components
# (low bass to high treble).

fft_spectrum = np.abs(np.fft.rfft(frame_1_windowed))
freq_bins = np.fft.rfftfreq(frame_length, 1 / sample_rate)

# 4. Mel-Filterbank / MFCC
# The human ear hears frequencies logarithmically (we distinguish differences
# between 100Hz and 200Hz much better than 10,000Hz and 10,100Hz).
# The Mel scale groups FFT bins into human-perceptible frequency bands.

spectogram = []
for i in range(0, len(audio_pcm) - frame_length, hop_length):
    frame = audio_pcm[i:i + frame_length] * hann_window
    fft_spectrum = np.abs(np.fft.rfft(frame))
    spectogram.append(fft_spectrum)
    
spectogram = np.array(spectogram).T  # Transpose to have frequency bins as rows

# 5. Visualization
# Visualizing the spectrogram can help us understand the frequency content of the
# audio over time.

plt.figure(figsize=(10, 5))

# Subplot 1: Time-domain audio signal
plt.subplot(3, 1, 1)
plt.plot(t, audio_pcm)
plt.title("Time-Domain Audio Signal")
plt.xlabel("Time (s)")
plt.ylabel("Amplitude")

# Subplot 2: Frequency-domain spectrum
plt.subplot(3, 1, 2)
plt.plot(freq_bins, fft_spectrum)
plt.title("Frequency-Domain Spectrum")
plt.xlabel("Frequency (Hz)")
plt.ylabel("Magnitude")

# Subplot 3: Spectrogram
plt.subplot(3, 1, 3)
plt.imshow(spectogram, aspect='auto', origin='lower')
plt.title("Spectrogram")
plt.xlabel("Time (s)")
plt.ylabel("Frequency (Hz)")

plt.tight_layout()
plt.show()