#include "../include/dft.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void compute_dft(const float *input, Complex *output, int N) {
    for (int k = 0; k < N; k++) {
        output[k].real = 0.0f;
        output[k].imag = 0.0f;
        
        for (int n = 0; n < N; n++) {
            float angle = (2.0f * (float)M_PI * (float)k * (float)n) / (float)N;
            output[k].real += input[n] * cosf(angle);
            output[k].imag -= input[n] * sinf(angle);
        }
    }
}
