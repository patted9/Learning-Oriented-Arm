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
    // Transmit the C-array audio confirmation clip via SAI1 Block B (PE3)
    if (HAL_SAI_Transmit_DMA(&hsai_BlockB1, (uint8_t*)confirmation_audio_data, AUDIO_SAMPLE_COUNT * 2) != HAL_OK) {
        // Handle transmission error if needed
        Error_Handler();
    }
}

// Optional: Callback when speaker audio finishes playing
void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI1_Block_B) {
        // Playback complete. You can add flags or re-trigger logic here.
    }
}
