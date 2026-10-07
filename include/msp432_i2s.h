#ifndef MSP432_I2S_H
#define MSP432_I2S_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize SSI2 on Port A (PA2=SCK, PA3=WS, PA4=SD) for I2S microphone
void msp432_i2s_init(uint32_t sysClockRate);

// Read a frame of 32-bit PCM audio samples from the microphone
void msp432_i2s_read_frame(float *output_buffer, uint16_t frame_size);

// Initialize UART0 backchannel (PA0=RX, PA1=TX) for USB streaming to PC
void msp432_uart_init(uint32_t sysClockRate, uint32_t baudRate);

#ifdef __cplusplus
}
#endif

#endif // MSP432_I2S_H