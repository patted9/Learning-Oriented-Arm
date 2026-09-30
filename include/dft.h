#ifndef DFT_H
#define DFT_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef COMPLEX_TYPEDEF
#define COMPLEX_TYPEDEF
typedef struct {
    float real;
    float imag;
} Complex;
#endif

void compute_dft(const float *input, Complex *output, int N);

#ifdef __cplusplus
}
#endif

#endif // DFT_H