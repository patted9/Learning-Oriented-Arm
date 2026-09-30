#ifndef DFT_H
#define DFT_H

// Reusable structure for handling complex numbers
typedef struct {
    float real;
    float imag;
} Complex;

/**
 * Computes the Discrete Fourier Transform (DFT) for a real input array.
 * @param input  Pointer to the array of real time-domain samples
 * @param output Pointer to the array of Complex structures to store results
 * @param N      The number of samples (size of both input and output arrays)
 */
void compute_dft(const float *input, Complex *output, int N);

#endif // DFT_H
