/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "mfcc.h"
#include "dma.h"
#include "sai.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <math.h>
#include <float.h>
#include "dsp/arm_math.h"
#include "dsp/arm_const_structs.h"
#include "dtw.h"
#include "confirmation_confirmation_dj_audio.h" // Include the header file containing the pre-computed MFCC sequences

#include "loa_release_mfcc.h" // Include the header file containing the pre-computed MFCC sequences for Chehan, DJ, and Niko
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#ifndef PI
#define PI 3.14159265358979323846f
#endif

// VAD (Voice Activity Detection) parameters
#define VAD_CALIBRATION_FRAMES 30U
#define VAD_END_SILENCE_FRAMES 10U
#define VAD_START_NOISE_MULTIPLIER 2.0f
#define VAD_END_NOISE_MULTIPLIER 2.0f
#define VAD_MIN_START_RMS 0.0015f
#define VAD_MIN_END_RMS 0.0010f

// DTW (Dynamic Time Warping) status codes
#define DTW_STATUS_NO_RESULT 0U
#define DTW_STATUS_SCORES_READY 1U
#define DTW_STATUS_BUFFER_OVERFLOW 2U
#define DTW_STATUS_COMPUTATION_ERROR 3U
#define DTW_MIN_UTTERANCE_FRAMES 15U // Minimum number of frames to consider for DTW comparison
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
#define FFT_SIZE 512 // Matches AUDIO_BUF_SIZE / 2
#define AUDIO_BUF_SIZE (FFT_SIZE * 4)
#define SPEAKER_FRAMES_PER_CHUNK 32767U

static int16_t speakerTxBuffer[SPEAKER_FRAMES_PER_CHUNK * 2]; // Stereo buffer for speaker test
static uint32_t speakerNextFrame = 0U; // Next frame index for speaker test
static volatile uint8_t speakerChunkDone = 0U; // Flag to indicate if the speaker chunk has been sent
static volatile uint8_t speakerPlaybackActive = 0U; // Flag to indicate if speaker playback is active
static volatile uint8_t speakerPlayRequest = 0U; // Flag to request speaker playback

// CMSIS-DSP RFFT (Real FFT) instance
arm_rfft_fast_instance_f32 fftInstance;

// Spectrum output buffer (FFT_SIZE / 2 bins)
float fftOutputBuf[FFT_SIZE];
float magnitudeBuf[FFT_SIZE / 2];

int32_t rxBuf[AUDIO_BUF_SIZE];			// Raw 24-bit audio aligned in 32-bit slots
float fftInputBuf[AUDIO_BUF_SIZE / 2];	// Buffer for DSP/FFT Processing

volatile uint8_t halfCpltFlag = 0;
volatile uint8_t fullCpltFlag = 0;

uint8_t syncHeader[2] = {0xAA, 0xBB};
uint8_t syncFooter[2] = {0xCC, 0xDD};

static float mfccCoefficients[MFCC_COEFF_COUNT];

// VAD (Voice Activity Detection) variables
static float vadNoiseSum = 0.0f;
static float vadNoiseFloor = 0.0f;
static uint32_t vadCalibrationCount = 0U;
static uint32_t vadSilenceCount = 0U;
static uint8_t vadCalibrated = 0U;
static uint8_t vadSpeechActive = 0U;

// Utterance detection variables
static float utteranceFrames[DTW_MAX_FRAMES][MFCC_COEFF_COUNT];
static uint16_t utteranceFrameCount = 0U;
static uint8_t utteranceOverflow = 0U;
static uint8_t loaLedOn = 0U; // Flag to indicate if the LOA LED is on

volatile float dtwTemplateScores[LOA_RELEASE_MFCC_TEMPLATE_COUNT];
volatile float dtwBestScore = -1.0f;
volatile uint32_t dtwBestMatch = 0U; /* 0: none; otherwise 1-based template index */
volatile uint32_t dtwInvalidTemplateCount = 0U;
volatile uint8_t dtwMatchFound = 0U;

volatile uint32_t vadCompleteCount = 0U; // Count of completed VAD detections
volatile uint32_t dtwComparedUtterances = 0U; // Count of utterances compared using DTW
volatile uint32_t dtwOverflowUtterances = 0U; // Count of utterances that overflowed the buffer
volatile uint32_t dtwTooShortUtterances = 0U; // Count of utterances that were too short for DTW comparison
volatile uint32_t dtwAcceptedUtterances = 0U; // Count of utterances that were accepted for DTW comparison

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */
void Speaker_Test_Play(void);
static void Speaker_Test_Service(void);

// VAD (Voice Activity Detection) function
static void VAD_Update(float frameRms);

// Utterance processing functions
static void ProcessMfccFrame(float frameRms);
static void DTW_CompareUtterance(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void Speaker_StartNextChunk(void)
{
    uint32_t framesRemaining = (uint32_t)CONFIRMATION_CONFIRMATION_DJ_SAMPLE_COUNT - speakerNextFrame;
    uint32_t framesToSend =
        (framesRemaining > SPEAKER_FRAMES_PER_CHUNK)
            ? SPEAKER_FRAMES_PER_CHUNK
            : framesRemaining;

    for (uint32_t i = 0U; i < framesToSend; ++i) {
        int16_t sample = confirmation_confirmation_dj_audio_data[speakerNextFrame + i];
        speakerTxBuffer[2U * i] = sample;
        speakerTxBuffer[(2U * i) + 1U] = sample;
    }

    speakerNextFrame += framesToSend;

    if (HAL_SAI_Transmit_DMA(
            &hsai_BlockB1,
            (uint8_t *)speakerTxBuffer,
            (uint16_t)(framesToSend * 2U)) != HAL_OK) {
        Error_Handler();
    }
}

void Speaker_Test_Play(void)
{
    if (speakerPlaybackActive != 0U) {
        return;
    }

    if (BSP_LED_On(LED3) != 0) {
        Error_Handler();
    }

    if (hsai_BlockB1.State != HAL_SAI_STATE_READY) {
        Error_Handler();
    }

    speakerNextFrame = 0U;
    speakerChunkDone = 0U;
    speakerPlaybackActive = 1U;
    Speaker_StartNextChunk();
}

static void Speaker_Test_Service(void) {
    if ((speakerPlaybackActive == 0U) || (speakerChunkDone == 0U)) {
        return;
    }

    speakerChunkDone = 0U;

    if (speakerNextFrame < CONFIRMATION_CONFIRMATION_DJ_SAMPLE_COUNT) {
        Speaker_StartNextChunk();
        return;
    }

    if (HAL_SAI_DMAStop(&hsai_BlockB1) != HAL_OK) {
        Error_Handler();
    }

    if (BSP_LED_Off(LED3) != 0) {
        Error_Handler();
    }

    vadSpeechActive = 0U;
    vadSilenceCount = 0U;
    utteranceFrameCount = 0U;
    utteranceOverflow = 0U;
    dtwMatchFound = 0U;
    halfCpltFlag = 0U;
    fullCpltFlag = 0U;
    speakerPlaybackActive = 0U;
}

static void VAD_Update(float frameRms) {
    if (vadCalibrated == 0U) {
        // Calibration phase
        vadNoiseSum += frameRms;
        vadCalibrationCount++;

        if (vadCalibrationCount >= VAD_CALIBRATION_FRAMES) {
            vadNoiseFloor = vadNoiseSum / (float)VAD_CALIBRATION_FRAMES;
            vadCalibrated = 1U;
        }

        return; // Skip further processing during calibration
    }

    float startThreshold = fmaxf(vadNoiseFloor * VAD_START_NOISE_MULTIPLIER, VAD_MIN_START_RMS);
    float endThreshold = fmaxf(vadNoiseFloor * VAD_END_NOISE_MULTIPLIER, VAD_MIN_END_RMS);

    if (vadSpeechActive == 0U) {
        // Check for speech start
        if (frameRms > startThreshold) {
            vadSpeechActive = 1U;
            vadSilenceCount = 0U; // Reset silence counter

            // if (BSP_LED_On(LED2) != 0) {
            //     Error_Handler();
            // }
        } else {
            // Update noise floor during silence
            vadNoiseFloor = (vadNoiseFloor * 0.99f) + (frameRms * 0.01f);
        }

        return; // Skip further processing if speech is not active
    }

    if (frameRms < endThreshold) {
        vadSilenceCount++;

        if (vadSilenceCount >= VAD_END_SILENCE_FRAMES) {
            vadSpeechActive = 0U;
            vadSilenceCount = 0U;

            // if (BSP_LED_Off(LED2) != 0) {
            //     Error_Handler();
            // }
        }
    } else {
        // Reset silence counter if speech is detected
        vadSilenceCount = 0U;
    }
}

static void DTW_CompareUtterance(void) {
    dtwBestScore = -1.0f;
    dtwBestMatch = 0U;
    dtwMatchFound = 0U;
    dtwInvalidTemplateCount = 0U;

    for (uint32_t i = 0U; i < LOA_RELEASE_MFCC_TEMPLATE_COUNT; ++i) {
        dtwTemplateScores[i] = -1.0f;
    }

    if (utteranceFrameCount == 0U) {
        return;
    }

    float bestDistance = FLT_MAX;
    uint32_t bestTemplateIndex = 0U;
    uint32_t validTemplateCount = 0U;

    for (uint32_t i = 0U; i < LOA_RELEASE_MFCC_TEMPLATE_COUNT; ++i) {
        const loa_release_mfcc_template_t *template =
            &loa_release_mfcc_templates[i];
        float distance = 0.0f;

        if (DTW_Compute(
                utteranceFrames,
                utteranceFrameCount,
                template->frames,
                template->frame_count,
                &distance) == 0) {
            dtwInvalidTemplateCount++;
            continue;
        }

        dtwTemplateScores[i] = distance;
        validTemplateCount++;

        if (distance < bestDistance) {
            bestDistance = distance;
            bestTemplateIndex = i;
        }
    }

    if (validTemplateCount == 0U) {
        return;
    }

    dtwBestScore = bestDistance;
    dtwBestMatch = bestTemplateIndex + 1U;

    const float MATCH_THRESHOLD = 7.0f;
    dtwMatchFound = (dtwBestScore < MATCH_THRESHOLD) ? 1U : 0U;
}

static void ProcessMfccFrame(float frameRms) {
    uint8_t wasSpeechActive = vadSpeechActive;

    VAD_Update(frameRms);

    if (vadSpeechActive != 0U) {
        if (utteranceOverflow == 0U) {
            if (utteranceFrameCount < DTW_MAX_FRAMES) {
                for (uint32_t coefficient = 0U;
                     coefficient < MFCC_COEFF_COUNT;
                     ++coefficient) {
                    utteranceFrames[utteranceFrameCount][coefficient] = mfccCoefficients[coefficient];
                }

                utteranceFrameCount++;
            } else {
                utteranceOverflow = 1U;
            }
        }

        return;
    }

    if (wasSpeechActive != 0U) {
      vadCompleteCount++; // Increment the count of completed VAD detections

      if (utteranceOverflow != 0U) {
        dtwOverflowUtterances++; // Increment the count of overflowed utterances
      } else if (utteranceFrameCount < DTW_MIN_UTTERANCE_FRAMES) {
        dtwTooShortUtterances++; // Increment the count of too short utterances
      } else {
        dtwComparedUtterances++; // Increment the count of accepted utterances for DTW comparison
      }

      dtwMatchFound = 0U; // Reset match found flag for the new utterance

      if (utteranceOverflow == 0U && utteranceFrameCount >= DTW_MIN_UTTERANCE_FRAMES) {
        DTW_CompareUtterance();

        if (dtwMatchFound != 0U) {
          dtwAcceptedUtterances++; // Increment the count of accepted utterances for DTW comparison

          loaLedOn = (uint8_t)!loaLedOn; // Toggle LOA LED state

          if (loaLedOn != 0U) {
            if (BSP_LED_On(LED2) != 0) {
                Error_Handler();
            }
          } else {
            if (BSP_LED_Off(LED2) != 0) {
                Error_Handler();
            }
          }

          Speaker_Test_Play(); // Play the confirmation audio
        }
      }

      utteranceFrameCount = 0U;
      utteranceOverflow = 0U;
    }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SAI1_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */

  // Initialize the 1024-point Real FFT structure
  arm_rfft_fast_init_f32(&fftInstance, FFT_SIZE);

  if (MFCC_Init() == 0) {
    Error_Handler();
  }

  if (BSP_LED_Init(LED2) != 0) {
      Error_Handler();
  }

  if (BSP_LED_Off(LED2) != 0) {
      Error_Handler();
  }

  if (BSP_LED_Init(LED3) != 0) {
      Error_Handler();
  }

  if (BSP_LED_Off(LED3) != 0) {
      Error_Handler();
  }

  // Start non-blocking circular audio capture
  if (HAL_SAI_Receive_DMA(&hsai_BlockA1, (uint8_t *)rxBuf, AUDIO_BUF_SIZE) != HAL_OK) {
      Error_Handler();
  }

  /* USER CODE END 2 */

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  if (BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI) != 0) {
      Error_Handler();
  }

  /* Infinite loop */
  while (1)
  {
    if ((speakerPlayRequest != 0U) && (speakerPlaybackActive == 0U)) {
        speakerPlayRequest = 0U;
        Speaker_Test_Play();
    }

    Speaker_Test_Service(); // Handle speaker playback service

    if (speakerPlaybackActive != 0U) {
      halfCpltFlag = 0U;
      fullCpltFlag = 0U;
      continue; // Skip further processing if speaker playback is active
    }

    /* USER CODE BEGIN 3 */
	  if ((halfCpltFlag != 0U) && (speakerPlaybackActive == 0U)) {
	      halfCpltFlag = 0;

        float sumSquares = 0.0f;

	      for (int i = 0; i < FFT_SIZE; i++) {
	          // Read only Left Channel (even indices: 0, 2, 4...)
	          int32_t sample24 = rxBuf[i * 2] >> 8;
	          float raw_float = (float)sample24 / 8388608.0f;

            sumSquares += raw_float * raw_float;

	          float hann = 0.5f * (1.0f - cosf(2.0f * PI * i / FFT_SIZE));
	          fftInputBuf[i] = raw_float * hann;
	      }

        float frameRms = sqrtf(sumSquares / (float)FFT_SIZE);

	      arm_rfft_fast_f32(&fftInstance, fftInputBuf, fftOutputBuf, 0);

        magnitudeBuf[0] = 0.0f; /* DC is excluded from the reference MFCCs. */
        for (uint32_t bin = 1U; bin < FFT_SIZE / 2U; ++bin) {
            float real = fftOutputBuf[2U * bin];
            float imag = fftOutputBuf[(2U * bin) + 1U];
            magnitudeBuf[bin] = sqrtf(real * real + imag * imag);
        }

	      magnitudeBuf[0] = 0.0f; // Suppress DC

        if (MFCC_Compute(magnitudeBuf, mfccCoefficients) == 0) {
          Error_Handler();
        }

        ProcessMfccFrame(frameRms);

	      if (huart3.gState == HAL_UART_STATE_READY) {
	          HAL_UART_Transmit(&huart3, syncHeader, 2, 10);
	          HAL_UART_Transmit_DMA(&huart3, (uint8_t*)mfccCoefficients, sizeof(mfccCoefficients));
	          while (huart3.gState != HAL_UART_STATE_READY);
	          HAL_UART_Transmit(&huart3, syncFooter, 2, 10);
	      }
	  }

	  if ((fullCpltFlag != 0U) && (speakerPlaybackActive == 0U)) {
	      fullCpltFlag = 0;

        float sumSquares = 0.0f;

	      for (int i = 0; i < FFT_SIZE; i++) {
	          // Read only Left Channel from second half
	          int32_t sample24 = rxBuf[1024 + (i * 2)] >> 8;
	          float raw_float = (float)sample24 / 8388608.0f;

            sumSquares += raw_float * raw_float;

	          float hann = 0.5f * (1.0f - cosf(2.0f * PI * i / FFT_SIZE));
	          fftInputBuf[i] = raw_float * hann;
	      }

	      float frameRms = sqrtf(sumSquares / (float)FFT_SIZE);

	      arm_rfft_fast_f32(&fftInstance, fftInputBuf, fftOutputBuf, 0);

            magnitudeBuf[0] = 0.0f; /* DC is excluded from the reference MFCCs. */
            for (uint32_t bin = 1U; bin < FFT_SIZE / 2U; ++bin) {
                float real = fftOutputBuf[2U * bin];
                float imag = fftOutputBuf[(2U * bin) + 1U];
                magnitudeBuf[bin] = sqrtf(real * real + imag * imag);
            }

        if (MFCC_Compute(magnitudeBuf, mfccCoefficients) == 0) {
          Error_Handler();
        }

        ProcessMfccFrame(frameRms);

	      if (huart3.gState == HAL_UART_STATE_READY) {
	          HAL_UART_Transmit(&huart3, syncHeader, 2, 10);
	          HAL_UART_Transmit_DMA(&huart3, (uint8_t*)mfccCoefficients, sizeof(mfccCoefficients));
	          while (huart3.gState != HAL_UART_STATE_READY);
	          HAL_UART_Transmit(&huart3, syncFooter, 2, 10);
	      }
	  }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = 64;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 12;
  RCC_OscInitStruct.PLL.PLLP = 1;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

// This callback automatically fires whenever the blue user button (PC13) is pressed
void BSP_PB_Callback(Button_TypeDef Button) {
    if ((Button == BUTTON_USER) && (speakerPlaybackActive == 0U)) {
        speakerPlayRequest = 1U;
    }
}

// Called when the first half of rxBuf (0 to 1023) is ready
void HAL_SAI_RxHalfCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI1_Block_A) {
        halfCpltFlag = 1;
    }
}

// Called when the second half of rxBuf (1024 to 2047) is ready
void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI1_Block_A) {
        fullCpltFlag = 1;
    }
}

void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI1_Block_B) {
        speakerChunkDone = 1U;
    }
}

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
