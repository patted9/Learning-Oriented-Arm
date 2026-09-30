#define _USE_MATH_DEFINES
#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>
#include <iomanip>

// Include C headers wrapped in extern "C"
extern "C" {
    #include "../include/dft.h"
    #include "../include/fft.h"
}

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define NUM_ITERATIONS 200

static void generate_test_frame(std::vector<float>& frame_buf) {
    for (size_t i = 0; i < frame_buf.size(); i++) {
        frame_buf[i] = 0.5f * std::sin(2.0f * (float)M_PI * 440.0f * (float)i / 16000.0f) +
                       0.3f * std::sin(2.0f * (float)M_PI * 880.0f * (float)i / 16000.0f);
    }
}

int main() {
    std::vector<int> frame_sizes = {128, 256, 512, 1024, 2048};

    std::cout << "=======================================================================\n";
    std::cout << "               DSP BENCHMARK: DFT O(N^2) vs FFT O(N log N)             \n";
    std::cout << "=======================================================================\n";
    std::cout << std::left << std::setw(12) << "Frame (N)" 
              << std::setw(20) << "DFT Avg Time (us)" 
              << std::setw(20) << "FFT Avg Time (us)" 
              << std::setw(15) << "Speedup Factor" << "\n";
    std::cout << "-----------------------------------------------------------------------\n";

    for (int N : frame_sizes) {
        std::vector<float> input_frame(N);
        std::vector<Complex> dft_out(N);
        std::vector<Complex> fft_buf(N);
        generate_test_frame(input_frame);

        // 1. Benchmark DFT
        auto start_dft = std::chrono::high_resolution_clock::now();
        for (int it = 0; it < NUM_ITERATIONS; it++) {
            compute_dft(input_frame.data(), dft_out.data(), N);
        }
        auto end_dft = std::chrono::high_resolution_clock::now();
        double dft_avg_us = std::chrono::duration<double, std::micro>(end_dft - start_dft).count() / NUM_ITERATIONS;

        // 2. Benchmark FFT
        auto start_fft = std::chrono::high_resolution_clock::now();
        for (int it = 0; it < NUM_ITERATIONS; it++) {
            for (int i = 0; i < N; i++) {
                fft_buf[i].real = input_frame[i];
                fft_buf[i].imag = 0.0f;
            }
            compute_fft(fft_buf.data(), N);
        }
        auto end_fft = std::chrono::high_resolution_clock::now();
        double fft_avg_us = std::chrono::duration<double, std::micro>(end_fft - start_fft).count() / NUM_ITERATIONS;

        double speedup = dft_avg_us / fft_avg_us;

        std::cout << std::left << std::setw(12) << N 
                  << std::setw(20) << std::fixed << std::setprecision(2) << dft_avg_us 
                  << std::setw(20) << std::fixed << std::setprecision(2) << fft_avg_us 
                  << std::setw(15) << std::fixed << std::setprecision(1) << speedup << "x\n";
    }

    std::cout << "=======================================================================\n";
    return 0;
}