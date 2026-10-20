#define _USE_MATH_DEFINES
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include "../include/fft.h"
#include "../include/mfcc.h"

#define SAMPLE_RATE 16000
#define FRAME_SIZE 512
#define HOP_SIZE 160

typedef struct {
    char chunk_id[4];          // "RIFF"
    uint32_t chunk_size;
    char format[4];            // "WAVE"
} RIFFHeader;

int main() {
    const char *wav_filepath = "reference/loa_release_chehan.wav";
    FILE *wav_file = fopen(wav_filepath, "rb");

    if (wav_file == NULL) {
        printf("Error: Could not open WAV file at '%s'. Ensure 'loa_release.wav' exists in the results directory!\n", wav_filepath);
        return 1;
    }

    // 1. Read outer RIFF Container Header
    RIFFHeader riff_header;
    if (fread(&riff_header, sizeof(RIFFHeader), 1, wav_file) != 1) {
        printf("Error: File is too short or corrupted.\n");
        fclose(wav_file);
        return 1;
    }

    if (riff_header.chunk_id[0] != 'R' || riff_header.chunk_id[1] != 'I' || 
        riff_header.chunk_id[2] != 'F' || riff_header.chunk_id[3] != 'F') {
        printf("Error: Input file is not a valid RIFF/WAV file!\n");
        fclose(wav_file);
        return 1;
    }

    // 2. Dynamically scan chunks to find 'fmt ' and 'data'
    char chunk_id[4];
    uint32_t chunk_size;
    uint32_t data_bytes = 0;
    long data_offset = 0;

    while (fread(chunk_id, 1, 4, wav_file) == 4) {
        if (fread(&chunk_size, sizeof(uint32_t), 1, wav_file) != 1) break;

        // Found raw audio sample chunk
        if (chunk_id[0] == 'd' && chunk_id[1] == 'a' && chunk_id[2] == 't' && chunk_id[3] == 'a') {
            data_bytes = chunk_size;
            data_offset = ftell(wav_file);
            break;
        }

        // Skip non-data metadata chunks (e.g., LIST, JUNK, INFO)
        fseek(wav_file, chunk_size, SEEK_CUR);
    }

    if (data_bytes == 0 || data_offset == 0) {
        printf("Error: Could not locate 'data' chunk in WAV file structure!\n");
        fclose(wav_file);
        return 1;
    }

    int total_samples = data_bytes / sizeof(int16_t);
    printf("--- WAV Parsing Summary ---\n");
    printf("Data offset located at byte: %ld\n", data_offset);
    printf("Total PCM Samples: %d (~%.2f seconds)\n", total_samples, (float)total_samples / SAMPLE_RATE);

    // 3. Read and normalize 16-bit PCM Audio Samples
    int16_t *raw_pcm = (int16_t *)malloc(total_samples * sizeof(int16_t));
    float *audio_pcm = (float *)malloc(total_samples * sizeof(float));

    if (!raw_pcm || !audio_pcm) {
        printf("Memory allocation failed for audio buffers!\n");
        fclose(wav_file);
        return 1;
    }

    fseek(wav_file, data_offset, SEEK_SET);
    fread(raw_pcm, sizeof(int16_t), total_samples, wav_file);
    fclose(wav_file);

    for (int i = 0; i < total_samples; i++) {
        audio_pcm[i] = (float)raw_pcm[i] / 32768.0f;
    }
    free(raw_pcm);

    // 4. Calculate total number of frames
    int num_frames = (total_samples - FRAME_SIZE) / HOP_SIZE + 1;
    if (num_frames <= 0) {
        printf("Error: Audio length is shorter than FRAME_SIZE (%d samples)!\n", FRAME_SIZE);
        free(audio_pcm);
        return 1;
    }

    printf("Processing %d frames across the audio signal...\n", num_frames);

    // 5. Initialize Hann Window
    float hann_window[FRAME_SIZE];
    for (int i = 0; i < FRAME_SIZE; i++) {
        hann_window[i] = 0.5f * (1.0f - cosf(2.0f * (float)M_PI * (float)i / (float)(FRAME_SIZE - 1)));
    }

    // 6. Execute DFT Frame-by-Frame
    float frame_input[FRAME_SIZE];
    Complex spectrum_output[FRAME_SIZE];

    FILE *csv_fp = fopen("data/spectrogram_data.csv", "w");
    if (csv_fp == NULL) {
        printf("Error creating 'data/spectrogram_data.csv'!\n");
        free(audio_pcm);
        return 1;
    }

    for (int f = 0; f < num_frames; f++) {
        int offset = f * HOP_SIZE;

        for (int i = 0; i < FRAME_SIZE; i++) {

            frame_input[i] = audio_pcm[offset + i] * hann_window[i];

            // Separate spectrum into complex for compute_fft()
            spectrum_output[i].real = frame_input[i];
            spectrum_output[i].imag = 0.0f;
        }
        
        // spectrum_output var get overwritten from signal input to spectrum output
        compute_fft(spectrum_output, FRAME_SIZE);
        compute_mfcc(spectrum_output, FRAME_SIZE, SAMPLE_RATE);
        

        for (int k = 0; k < FRAME_SIZE / 2; k++) {
            float magnitude = sqrtf(spectrum_output[k].real * spectrum_output[k].real + 
                                   spectrum_output[k].imag * spectrum_output[k].imag);
            fprintf(csv_fp, "%.6f", magnitude);
            if (k < (FRAME_SIZE / 2) - 1) fprintf(csv_fp, ",");
        }
        fprintf(csv_fp, "\n");

    }

    fclose(csv_fp);
    free(audio_pcm);
    printf("Successfully exported %d frames to 'results/spectrogram_data.csv'!\n", num_frames);

    return 0;
}