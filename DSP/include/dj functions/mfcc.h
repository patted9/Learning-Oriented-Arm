#ifndef MFCC_H
#define MFCC_H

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

void compute_logPower(Complex *spectrum, int frame_size);
void compute_mfcc(Complex *spectrum, int frame_size, int sample_rate);

#ifdef __cplusplus
}
#endif

#endif // MFCC_H