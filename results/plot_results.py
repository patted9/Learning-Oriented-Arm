import os
import numpy as np
import matplotlib.pyplot as plt

# Get directory where this script is located
script_dir = os.path.dirname(os.path.abspath(__file__))
csv_path = os.path.join(script_dir, "spectrogram_data.csv")

try:
    spectrogram_data = np.loadtxt(csv_path, delimiter=",")
except OSError:
    print(f"Error: Could not find '{csv_path}'. Run the C program from the root project folder first!")
    exit()

sample_rate = 16000
frame_size = 512
hop_size = 160

spectrogram_matrix = spectrogram_data.T
spectrogram_db = 20 * np.log10(spectrogram_matrix + 1e-6)

plt.figure(figsize=(12, 6))

# Plot 1: Spectrogram
plt.subplot(2, 1, 1)
plt.imshow(
    spectrogram_db, 
    aspect='auto', 
    origin='lower', 
    extent=[0, spectrogram_data.shape[0], 0, sample_rate / 2],
    cmap='magma'
)
plt.title("C DSP Output: Audio Spectrogram")
plt.xlabel("Time Frames")
plt.ylabel("Frequency (Hz)")
plt.colorbar(label="Magnitude (dB)")

# Plot 2: Frame FFT Slice
plt.subplot(2, 1, 2)
freq_axis = np.linspace(0, sample_rate / 2, frame_size // 2)
plt.plot(freq_axis, spectrogram_matrix[:, 5])
plt.title("C DSP Output: Frequency Spectrum (Frame #5)")
plt.xlabel("Frequency (Hz)")
plt.ylabel("Linear Magnitude")
plt.grid(True)

plt.tight_layout()

# Save plot output inside results/
output_plot_path = os.path.join(script_dir, "spectrogram_plot.png")
plt.savefig(output_plot_path, dpi=300)
print(f"Plot successfully saved to '{output_plot_path}'")
plt.show()