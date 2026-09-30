# Capstone-Audio-Engineering-Component

## Overview
The **Capstone-Audio-Engineering-Component** is a dedicated C/C++ digital signal processing (DSP) subsystem developed for real-time audio analysis and spectral processing. Designed as part of an engineering capstone project, this component provides lightweight, low-latency algorithms—including Discrete Fourier Transform (DFT) and Cooley-Tukey Fast Fourier Transform (FFT) implementations—for analyzing complex audio signals, generating spectral data, and benchmarking performance against varying audio frame sizes.

---

## Repository Structure

```text
├── bench/
│   ├── test_bench.cpp        # C++ benchmark timing harness (using std::chrono)
│   └── run_bench.exe         # Compiled benchmarking executable
├── data/
│   └── plot_results.py       # Python script for generating spectrograms and plots
├── include/
│   ├── dft.h                 # Header file for DFT implementation
│   └── fft.h                 # Header file for FFT implementation
├── results/
│   ├── loa_release.wav       # Input test audio file
│   └── spectrogram_data.csv  # Exported spectral data for visualization
└── test/
    ├── dft.c                 # O(N^2) Discrete Fourier Transform implementation
    ├── fft.c                 # O(N log N) Fast Fourier Transform implementation
    ├── sample_test.c         # Audio sample processing test harness
    └── sinewaves_test.c       # Synthetic sine wave generator test harness