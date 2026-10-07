#ifndef FFT_H
#define FFT_H

#ifdef __cplusplus
extern "C" {
#endif

// Complex number structure
#ifndef COMPLEX_TYPEDEF
#define COMPLEX_TYPEDEF
typedef struct {
    float real;
    float imag;
} Complex;
#endif

/**
 * Computes the In-Place Radix-2 Cooley-Tukey Fast Fourier Transform (FFT).
 * 
 * @param x Input array of complex numbers (overwritten with output spectrum)
 * @param N Length of the input array (MUST be a power of 2, e.g., 512)
 */
void compute_fft(Complex *x, int N);

/**
 * Helper function to reverse bits of an index for bit-reversal sorting.
 */
unsigned int bit_reverse(unsigned int index, int log2N);

#ifdef __cplusplus
}
#endif

#endif // FFT_H