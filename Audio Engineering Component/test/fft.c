#define _USE_MATH_DEFINES
#include <math.h>
#include "fft.h"

unsigned int bit_reverse(unsigned int index, int log2N) {
    unsigned int reversed = 0;
    for (int i = 0; i < log2N; i++) {
        if (index & (1 << i)) {
            reversed |= (1 << (log2N - 1 - i));
        }
    }
    return reversed;
}

void compute_fft(Complex *x, int N) {
    // 1. Calculate log2(N)
    int log2N = 0;
    while ((1 << log2N) < N) {
        log2N++;
    }

    // 2. Bit-Reversal Permutation
    for (unsigned int i = 0; i < (unsigned int)N; i++) {
        unsigned int j = bit_reverse(i, log2N);
        if (i < j) {
            Complex temp = x[i];
            x[i] = x[j];
            x[j] = temp;
        }
    }

    // 3. Cooley-Tukey Butterfly Stages
    for (int len = 2; len <= N; len <<= 1) {
        float angle = -2.0f * (float)M_PI / (float)len;
        Complex wlen = { cosf(angle), sinf(angle) };

        for (int i = 0; i < N; i += len) {
            Complex w = { 1.0f, 0.0f };
            int half_len = len / 2;

            for (int j = 0; j < half_len; j++) {
                Complex u = x[i + j];
                Complex v = {
                    x[i + j + half_len].real * w.real - x[i + j + half_len].imag * w.imag,
                    x[i + j + half_len].real * w.imag + x[i + j + half_len].imag * w.real
                };

                // Butterfly operations
                x[i + j].real = u.real + v.real;
                x[i + j].imag = u.imag + v.imag;

                x[i + j + half_len].real = u.real - v.real;
                x[i + j + half_len].imag = u.imag - v.imag;

                // Update Twiddle Factor (w = w * wlen)
                float next_w_real = w.real * wlen.real - w.imag * wlen.imag;
                float next_w_imag = w.real * wlen.imag + w.imag * wlen.real;
                w.real = next_w_real;
                w.imag = next_w_imag;
            }
        }
    }
}