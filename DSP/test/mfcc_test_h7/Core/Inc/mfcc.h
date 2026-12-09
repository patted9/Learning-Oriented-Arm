#ifndef MFCC_H
#define MFCC_H

#define MFCC_FFT_SIZE 512U
#define MFCC_MAG_BINS (MFCC_FFT_SIZE / 2U)
#define MFCC_MEL_BANDS 26U
#define MFCC_COEFF_COUNT 13U

int MFCC_Init(void);
int MFCC_Compute(const float magnitudes[MFCC_MAG_BINS], float coefficients[MFCC_COEFF_COUNT]);

#endif