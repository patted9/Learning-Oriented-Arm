#include "main.h"
#include "sai.h"
#include "dma.h"
#include "usart.h"
#include "gpio.h"
#include <math.h>

#define AUDIO_FRAME_SIZE 512
#define DMA_BUFFER_SIZE  (AUDIO_FRAME_SIZE * 2)

// 32-bit DMA Ping-Pong buffer (First half = Buffer A, Second half = Buffer B)
int32_t rx_buffer[DMA_BUFFER_SIZE];
float audio_float_frame[AUDIO_FRAME_SIZE];

volatile uint8_t half_transfer_complete = 0;
volatile uint8_t full_transfer_complete = 0;

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SAI1_Init();
  MX_USART3_UART_Init(); // ST-Link Virtual COM port on Nucleo

  // Start continuous DMA I2S capture from microphone
  HAL_SAI_Receive_DMA(&hsai_BlockA1, (uint8_t*)rx_buffer, DMA_BUFFER_SIZE);

  while (1)
  {
    // Process Buffer A (First half filled by DMA)
    if (half_transfer_complete)
    {
      for (int i = 0; i < AUDIO_FRAME_SIZE; i++) {
        // Shift 24-bit PCM data and scale to normalized float (-1.0 to +1.0)
        int32_t raw_pcm = rx_buffer[i] >> 8; 
        audio_float_frame[i] = (float)raw_pcm / 8388608.0f;
      }

      // TODO: Pass audio_float_frame into compute_fft() or stream over UART
      half_transfer_complete = 0;
    }

    // Process Buffer B (Second half filled by DMA)
    if (full_transfer_complete)
    {
      for (int i = 0; i < AUDIO_FRAME_SIZE; i++) {
        int32_t raw_pcm = rx_buffer[i + AUDIO_FRAME_SIZE] >> 8;
        audio_float_frame[i] = (float)raw_pcm / 8388608.0f;
      }

      // TODO: Pass audio_float_frame into compute_fft() or stream over UART
      full_transfer_complete = 0;
    }
  }
}

// DMA Interrupt Callbacks
void HAL_SAI_RxHalfCpltCallback(SAI_HandleTypeDef *hsai) {
  half_transfer_complete = 1;
}

void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai) {
  full_transfer_complete = 1;
}