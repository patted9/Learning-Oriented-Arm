#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "inc/hw_memmap.h"
#include "../../include/fft.h"
#include "../../include/msp432_i2s.h"

#define FFT_SIZE 512
#define MAG_SIZE (FFT_SIZE / 2)

static float audio_in_buffer[FFT_SIZE];
static Complex fft_work_buffer[FFT_SIZE];
static float magnitude[MAG_SIZE];

static const uint8_t SYNC_HEADER[2] = {0xAA, 0xBB};
static const uint8_t SYNC_FOOTER[2] = {0xCC, 0xDD};

int main(void) {
    // 1. Configure system clock to 120 MHz
    uint32_t sysClock = SysCtlClockFreqSet((SYSCTL_XTAL_25MHZ |
                                             SYSCTL_OSC_MAIN |
                                             SYSCTL_USE_PLL |
                                             SYSCTL_CFG_VCO_480), 120000000);

    // 2. Initialize peripherals
    msp432_i2s_init(sysClock);
    msp432_uart_init(sysClock, 115200);

    while (1) {
        // Step A: Read live PCM frame from microphone
        msp432_i2s_read_frame(audio_in_buffer, FFT_SIZE);

        // Step B: Load real PCM into complex array for FFT
        for (int i = 0; i < FFT_SIZE; i++) {
            fft_work_buffer[i].real = audio_in_buffer[i];
            fft_work_buffer[i].imag = 0.0f;
        }

        // Step C: Execute Radix-2 Cooley-Tukey FFT on ARM Cortex-M4
        compute_fft(fft_work_buffer, FFT_SIZE);

        // Step D: Calculate real spectral magnitudes
        for (int k = 0; k < MAG_SIZE; k++) {
            float re = fft_work_buffer[k].real;
            float im = fft_work_buffer[k].imag;
            magnitude[k] = sqrtf(re * re + im * im);
        }

        // Step E: Send telemetry packet to Python (Header -> Payload -> Footer)
        for (int h = 0; h < 2; h++) UARTCharPut(UART0_BASE, SYNC_HEADER[h]);

        uint8_t *raw_bytes = (uint8_t *)magnitude;
        for (size_t b = 0; b < MAG_SIZE * sizeof(float); b++) {
            UARTCharPut(UART0_BASE, raw_bytes[b]);
        }

        for (int f = 0; f < 2; f++) UARTCharPut(UART0_BASE, SYNC_FOOTER[f]);
    }
}