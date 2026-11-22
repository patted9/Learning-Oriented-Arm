/*
 * speaker_test.c
 *
 *  Created on: Oct 19, 2026
 *      Author: Deyontae Patterson
 */

#include "main.h"
#include "sai.h"
#include "audio_sample.h"

// Reference the Block B handle initialized by CubeMX
extern SAI_HandleTypeDef hsai_BlockB1;

void Speaker_Test_Play(void) {
    if (hsai_BlockB1.State == HAL_SAI_STATE_READY) {
        if (HAL_SAI_Transmit_DMA(&hsai_BlockB1, (uint8_t *)confirmation_audio_data,
                                 (uint16_t)AUDIO_SAMPLE_COUNT) != HAL_OK) {
            Error_Handler();
        }
    }
}

