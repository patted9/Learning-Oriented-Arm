#include "mfcc.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define MFCC_SAMPLE_RATE_HZ 15625.0f
#define MFCC_LOWER_HZ 20.0f
#define MFCC_LOG_FLOOR 1.0e-10f
#define MFCC_PI 3.14159265358979323846f
#define MFCC_SPECTRUM_BINS (MFCC_FFT_SIZE / 2U + 1U)

static uint16_t left_bins[MFCC_MEL_BANDS];
static uint16_t centre_bins[MFCC_MEL_BANDS];
static uint16_t right_bins[MFCC_MEL_BANDS];
static float dct_basis[MFCC_COEFF_COUNT][MFCC_MEL_BANDS];
static uint8_t initialized = 0U;

static float hz_to_mel(float hz) {
    return 1125.0f * log1pf(hz / 700.0f);
}

static float mel_to_hz(float mel) {
    return 700.0f * expm1f(mel / 1125.0f);
}

int MFCC_Init(void) {
    float lower_mel = hz_to_mel(MFCC_LOWER_HZ);
    float upper_mel = hz_to_mel(MFCC_SAMPLE_RATE_HZ / 2.0f);
    float mel_step = (upper_mel - lower_mel) / (MFCC_MEL_BANDS + 1U);
    int32_t bin_points[MFCC_MEL_BANDS + 2U];

    initialized = 0U;

    for (uint32_t i = 0U; i < MFCC_MEL_BANDS + 2U; ++i) {
        float mel = lower_mel + (float)i * mel_step;
        float hz = mel_to_hz(mel);
        float bin_position = (float)(MFCC_FFT_SIZE + 1U) * hz / MFCC_SAMPLE_RATE_HZ;
        int32_t bin = (int32_t)floorf(bin_position);

        if (bin < 0 || bin >= (int32_t)MFCC_SPECTRUM_BINS) {
            return 0;
        }

        bin_points[i] = bin;
    }

    for(uint32_t band = 0U; band < MFCC_MEL_BANDS; ++band) {
        int32_t left = bin_points[band];
        int32_t centre = bin_points[band + 1U];
        int32_t right = bin_points[band + 2U];

        if (!(left < centre && centre < right)) {
            return 0;
        }

        left_bins[band] = (uint16_t)left;
        centre_bins[band] = (uint16_t)centre;
        right_bins[band] = (uint16_t)right;
    }

    for (uint32_t coefficient = 0U; coefficient < MFCC_COEFF_COUNT; ++coefficient) {
        float scale = (coefficient == 0U) ? sqrtf(1.0f / MFCC_MEL_BANDS) : sqrtf(2.0f / MFCC_MEL_BANDS);

        for (uint32_t band = 0U; band < MFCC_MEL_BANDS; ++band) {
            float angle = MFCC_PI * (2.0f * (float)band + 1.0f) * (float)coefficient / (2.0f * MFCC_MEL_BANDS);

            dct_basis[coefficient][band] = scale * cosf(angle);
        }
    }

    initialized = 1U;
    return 1;
}

int MFCC_Compute(const float magnitudes[MFCC_MAG_BINS], float coefficients[MFCC_COEFF_COUNT]) {
    float power_spectrum[MFCC_SPECTRUM_BINS] = {0.0f};
    float log_mel_power[MFCC_MEL_BANDS];

    if ((initialized == 0U) || (magnitudes == NULL) || (coefficients == NULL)) {
        return 0;
    }

    for (uint32_t bin = 0U; bin < MFCC_MAG_BINS; ++bin) {
        float magnitude = magnitudes[bin];

        if (!isfinite(magnitude) || (magnitude < 0.0f)) {
            return 0;
        }

        power_spectrum[bin] = magnitude * magnitude;
    }

    for (uint32_t band = 0U; band < MFCC_MEL_BANDS; ++band) {
        float sum = 0.0f;

        for (uint32_t bin = left_bins[band]; bin <= right_bins[band]; ++bin) {
            float weight;

            if (bin <= centre_bins[band]) {
                weight = (float)(bin - left_bins[band]) / (float)(centre_bins[band] - left_bins[band]);
            } else {
                weight = (float)(right_bins[band] - bin) / (float)(right_bins[band] - centre_bins[band]);
            }

            sum += weight * power_spectrum[bin];
        }

        log_mel_power[band] = log10f(sum + MFCC_LOG_FLOOR);
    }

    for (uint32_t coefficient = 0U; coefficient < MFCC_COEFF_COUNT; ++coefficient) {
        float sum = 0.0f;

        for (uint32_t band = 0U; band < MFCC_MEL_BANDS; ++band) {
            sum += dct_basis[coefficient][band] * log_mel_power[band];
        }

        coefficients[coefficient] = sum;
    }

    return 1;
}