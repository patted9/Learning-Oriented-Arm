#define _USE_MATH_DEFINES // Enables M_PI in math.h
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "dft.h"

#define SAMPLE_RATE 16000
#define DURATION 1 // Duration of the audio sample in seconds
#define AUDIO_LENGTH (SAMPLE_RATE * DURATION) // Total number of samples in the audio sample

#define FRAME_SIZE 512
#define HOP_SIZE 160
#define NUM_FRAMES ((SAMPLE_RATE - FRAME_SIZE) / HOP_SIZE + 1)

static float frame[FRAME_SIZE];
static Complex spectrum[FRAME_SIZE];
static float window[FRAME_SIZE];

int main() {
    // 1. Audio Sample Generation (Statically allocated array - No malloc/free needed)
    float audio_sample[AUDIO_LENGTH];
    float noise[AUDIO_LENGTH];
    float audio_pcm[AUDIO_LENGTH];

    // Initialize arrays (simplified for this example)
    for (int i = 0; i < AUDIO_LENGTH; i++) {
        audio_sample[i] = 0.5f * sinf(2.0f * M_PI * 440.0f * (float)i / (float)SAMPLE_RATE) +
                           0.3f * sinf(2.0f * M_PI * 880.0f * (float)i / (float)SAMPLE_RATE) +
                           0.2f * sinf(2.0f * M_PI * 1760.0f * (float)i / (float)SAMPLE_RATE);
        noise[i] = 0.0f;
        audio_pcm[i] = audio_sample[i] + noise[i];
    }

    printf("Total samples collected: %d\n", AUDIO_LENGTH);

    // 2. Framing & Windowing Setup
    float hann_window_buffer[FRAME_SIZE];
    float windowed_buffer[FRAME_SIZE];

    for (int i = 0; i < FRAME_SIZE; i++) {
        hann_window_buffer[i] = 0.5f * (1.0f - cosf(2.0f * (float)M_PI * (float)i / (float)(FRAME_SIZE - 1)));
        window[i] = hann_window_buffer[i];
    }

    for (int i = 0; i < FRAME_SIZE; i++) {
        windowed_buffer[i] = audio_pcm[i] * hann_window_buffer[i];
    }
    
    // 3. Frame-by-Frame Processing Loop
    float spectrogram[NUM_FRAMES][FRAME_SIZE];

    for (int frame_index = 0; frame_index < NUM_FRAMES; frame_index++) {
        int offset = frame_index * HOP_SIZE;

        for (int i = 0; i < FRAME_SIZE; i++) {
            frame[i] = audio_sample[offset + i] * window[i];
        }

        compute_dft(frame, spectrum, FRAME_SIZE);

        for (int i = 0; i < FRAME_SIZE; i++) {
            spectrogram[frame_index][i] = sqrtf(spectrum[i].real * spectrum[i].real + 
                                               spectrum[i].imag * spectrum[i].imag);
        }
    }

    printf("Successfully processed %d frames!\n", NUM_FRAMES);

    // 4. Export CSV directly into the results/ directory
    FILE *fp = fopen("results/spectrogram_data.csv", "w");
    if (fp == NULL) {
        printf("Error opening 'results/spectrogram_data.csv'. Ensure the 'results' directory exists!\n");
        return 1;
    }

    for (int f = 0; f < NUM_FRAMES; f++) {
        for (int k = 0; k < FRAME_SIZE / 2; k++) {
            fprintf(fp, "%.6f", spectrogram[f][k]);
            if (k < (FRAME_SIZE / 2) - 1) fprintf(fp, ",");
        }
        fprintf(fp, "\n");
    }
    fclose(fp);
    printf("Exported spectrogram matrix to 'results/spectrogram_data.csv'\n");

    return 0;
}
