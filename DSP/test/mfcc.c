#define _USE_MATH_DEFINES
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include "../include/fft.h"

#define NUM_MEL_BINS 26

float reg_to_mel(float reg) {
    return 1125.0*logf(1.0 + reg/700.0);
}

float mel_to_reg(float mel) {
    return 700.0*(expf(mel/1125.0) - 1);
}

float filter(const float *power_arr, int left, int peak, int right) {
    float sum = 0.0f;

    for (int k = left; k <= right; k++) {
        float weight = 0.0f;

        // Left side of triangle
        if (k <= peak && peak > left) {
            weight = (float)(k - left) / (float)(peak - left);
        } 
        // Right side of triangle
        else if (k > peak && right > peak) {
            weight = (float)(right - k) / (float)(right - peak);
        }

        sum += weight*power_arr[k];
    }

    return sum;
}

void compute_1D_dct(float *coefficients, float *mel_triang_log_pwr, int size) {

    for(int k=0; k<size; k++) {

        float sum = 0.0;

        for(int n=0; n<size; n++) {
            sum += mel_triang_log_pwr[n]*cosf((M_PI*(2*n + 1)*k)/(2*size));
        }

        if(k==0) {
            coefficients[k] = sqrtf(1/((float)size))*sum;
        }
        else {
            coefficients[k] = sqrtf(2/((float)size))*sum;
        }
    }

}

void compute_mfcc(Complex *spectrum, int frame_size, int sample_rate) {

    // 1. Take power of FFT
    float power_arr[frame_size];
    for(int i=0; i<frame_size; i++) {
        power_arr[i] = (spectrum[i].real)*(spectrum[i].real) + (spectrum[i].imag)*(spectrum[i].imag);
    }

    // 2. Create Mel filterbank
    float upper_mel_bound = reg_to_mel(sample_rate/2.0);
    float lower_mel_bound = reg_to_mel(20.0);
    float mel_step = ((float)upper_mel_bound - (float)lower_mel_bound)/((float)NUM_MEL_BINS+1.0);

    float mel_freqs[NUM_MEL_BINS+2];
    float mel_fft_bin[NUM_MEL_BINS+2];
    int filterbank_verticies[NUM_MEL_BINS+2];
    float *mel_triang_log_pwr = malloc(sizeof(float)*NUM_MEL_BINS);

    // fft_bins_filterbank are Mel triangle vertices
    for(int i=0; i<(NUM_MEL_BINS+2); i++) {
        mel_freqs[i] = lower_mel_bound + i*mel_step;
        mel_fft_bin[i] = mel_to_reg(mel_freqs[i]);
        filterbank_verticies[i] = (int)floorf((frame_size + 1) * mel_fft_bin[i] / sample_rate);
    }
    
    // 3. Pass power values through Mel filterbank triangles & take Log
    float mel_triang_power[NUM_MEL_BINS];
    for(int i=0; i<NUM_MEL_BINS; i++) {
        mel_triang_power[i] = filter(power_arr, filterbank_verticies[i], filterbank_verticies[i+1], filterbank_verticies[i+2]);
        mel_triang_log_pwr[i] = log10f(mel_triang_power[i] + 1e-10f);
    }

    // 4. Take discrete-cosine transform
    float *coefficients = malloc(sizeof(float)*NUM_MEL_BINS);
    compute_1D_dct(coefficients, mel_triang_log_pwr, NUM_MEL_BINS);
    free(mel_triang_log_pwr);

    printf("Coefficients:\n");
    for(int j=0; j<NUM_MEL_BINS; j++) {
        printf("%f, ", coefficients[j]);
    }
    printf("\n");
    free(coefficients);
}
