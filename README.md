# Capstone-Audio-Engineering-Component

## Overview
The **Capstone-Audio-Engineering-Component** is a high-performance C/C++ digital signal processing (DSP) subsystem developed for real-time audio analysis and spectral processing. Designed as a core module for an engineering capstone project, this repository implements low-latency algorithms—including Discrete Fourier Transform (DFT) and Cooley-Tukey Fast Fourier Transform (FFT)—to compute frequency spectrums, process audio frames, and evaluate time-complexity metrics across varying frame sizes ($N$).

---

## Repository Structure

```text
├── bench/
│   └── test_bench.cpp        # C++ benchmarking harness (using std::chrono)
├── data/
│   └── plot_results.py       # Python plotting script for spectrograms & spectrums
├── include/
│   ├── dft.h                 # Discrete Fourier Transform header
│   └── fft.h                 # Fast Fourier Transform header
├── results/
│   ├── loa_release.wav       # Input WAV audio file
│   └── spectrogram_data.csv  # Output spectral data
└── test/
    ├── dft.c                 # DFT implementation
    ├── fft.c                 # FFT implementation
    ├── sample_test.c         # WAV audio file processing test
    └── sinewaves_test.c      # Synthetic sine wave processing test

```

# Instructions!

## Pre-requisites
pip install numpy matplotlib pandas

## Build Sine Wave Test Executable
gcc .\test\sinewaves_test.c .\test\dft.c -I.\include -o sinewavetest.exe -lm

## Build Sample Audio Test Executable
gcc .\test\sample_test.c .\test\dft.c -I.\include -o sampletest.exe -lm

## Build Performance Benchmark Executable
g++ -O3 -std=c++17 .\bench\test_bench.cpp .\test\dft.c .\test\fft.c -I.\include -o .\bench\run_bench.exe

## Running Synthetic Sine Wave Test
.\sinewavetest.exe

## Running Sample Audio Test
.\sampletest.exe

## Plotting Results
python .\data\plot_results.py

# Execute the benchmark suite
.\bench\run_bench.exe

