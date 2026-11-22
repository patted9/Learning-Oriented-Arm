/*
 * speaker_test.c
 *
 *  Created on: Oct 19, 2026
 *      Author: Deyontae Patterson
 */

#include "main.h"
#include "sai.h"
#include "audio_sample.h"

#define FRAMES_PER_CHUNK 32767U

// Reference the Block B handle initialized by CubeMX
extern SAI_HandleTypeDef hsai_BlockB1;

static int16_t txBuffer[FRAMES_PER_CHUNK * 2U];
static uint32_t nextFrame = 0U;
static volatile uint8_t chunkDone = 0U;
static uint8_t playbackActive = 0U;

static void StartNextChunk(void) {
    uint32_t framesRemaining = (uint32_t)AUDIO_SAMPLE_COUNT - nextFrame;
    uint32_t framesToSend = (framesRemaining > FRAMES_PER_CHUNK) ? FRAMES_PER_CHUNK : framesRemaining;

    for (uint32_t i = 0; i < framesToSend; i++) {
        int16_t sample = confirmation_audio_data[nextFrame + i];
        txBuffer[2U * i] = sample;
        txBuffer[(2U* i) + 1U] = sample;
    }

    nextFrame += framesToSend;

    if (HAL_SAI_Transmit_DMA(&hsai_BlockB1, (uint8_t *)txBuffer, (uint16_t)(framesToSend * 2U)) != HAL_OK) {
        Error_Handler();
    }
}

void Speaker_Test_Play(void) {
    if (playbackActive != 0U || hsai_BlockB1.State != HAL_SAI_STATE_READY) {
        return;
    }

    nextFrame = 0U;
    chunkDone = 0U;
    playbackActive = 1U;
    StartNextChunk();
}

void Speaker_Test_Service(void) {
    if (playbackActive == 0U || chunkDone == 0U) {
        return;
    }

    chunkDone = 0U;

    if (nextFrame < AUDIO_SAMPLE_COUNT) {
        StartNextChunk();
    } else {
        if (HAL_SAI_DMAStop(&hsai_BlockB1) != HAL_OK) {
            Error_Handler();
        }

        playbackActive = 0U;
    }
}

void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai) {
    static volatile uint32_t saiTxCompleteCount = 0U;
    
    if (hsai->Instance == SAI1_Block_B) {
        saiTxCompleteCount++;
        chunkDone = 1U;
    }
}