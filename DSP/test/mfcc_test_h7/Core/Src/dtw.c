#include "dtw.h"

#include <float.h>
#include <math.h>
#include <stddef.h>

int DTW_Compute(const float sequence[][MFCC_COEFF_COUNT], uint16_t seqLength, const float reference[][MFCC_COEFF_COUNT], uint32_t referenceLength, float *distance) {
    static float costA[DTW_MAX_FRAMES + 1U];
    static float costB[DTW_MAX_FRAMES + 1U];
    static uint16_t lengthA[DTW_MAX_FRAMES + 1U];
    static uint16_t lengthB[DTW_MAX_FRAMES + 1U];

    float *previousCost = costA;
    float *currentCost = costB;
    uint16_t *previousLength = lengthA;
    uint16_t *currentLength = lengthB;

    if ((sequence == NULL) || (reference == NULL) || (distance == NULL) ||
        (seqLength == 0U) || (referenceLength == 0U) ||
        (seqLength > DTW_MAX_FRAMES) ||
        (referenceLength > DTW_MAX_FRAMES)) {
        return 0;
    }

    for (uint16_t i = 0U; i < seqLength; ++i) {
        for (uint32_t coefficient = 0U;
             coefficient < MFCC_COEFF_COUNT;
             ++coefficient) {
            if (!isfinite(sequence[i][coefficient])) {
                return 0;
            }
        }
    }

    for (uint16_t j = 0U; j < referenceLength; ++j) {
        for (uint32_t coefficient = 0U;
             coefficient < MFCC_COEFF_COUNT;
             ++coefficient) {
            if (!isfinite(reference[j][coefficient])) {
                return 0;
            }
        }
    }

    for (uint16_t j = 0U; j <= referenceLength; ++j) {
        previousCost[j] = FLT_MAX;
        previousLength[j] = 0U;
    }

    previousCost[0] = 0.0f;

    for (uint16_t i = 1U; i <= seqLength; ++i) {
        currentCost[0] = FLT_MAX;
        currentLength[0] = 0U;

        for (uint16_t j = 1U; j <= referenceLength; ++j) {
            float localCost = 0.0f;

            for (uint32_t coefficient = 0U;
                 coefficient < MFCC_COEFF_COUNT;
                 ++coefficient) {
                float difference =
                    sequence[i - 1U][coefficient] -
                    reference[j - 1U][coefficient];

                localCost += difference * difference;
            }

            float bestCost = FLT_MAX;
            uint16_t bestLength = 0U;

            if (previousCost[j - 1U] < FLT_MAX) {
                bestCost = previousCost[j - 1U];
                bestLength = previousLength[j - 1U];
            }

            if (previousCost[j] < bestCost) {
                bestCost = previousCost[j];
                bestLength = previousLength[j];
            }

            if (currentCost[j - 1U] < bestCost) {
                bestCost = currentCost[j - 1U];
                bestLength = currentLength[j - 1U];
            }

            if ((bestCost < FLT_MAX) && (bestLength < UINT16_MAX)) {
                currentCost[j] = bestCost + localCost;
                currentLength[j] = bestLength + 1U;
            } else {
                currentCost[j] = FLT_MAX;
                currentLength[j] = 0U;
            }
        }

        float *costSwap = previousCost;
        previousCost = currentCost;
        currentCost = costSwap;

        uint16_t *lengthSwap = previousLength;
        previousLength = currentLength;
        currentLength = lengthSwap;
    }

    uint16_t pathLength = previousLength[referenceLength];
    float totalCost = previousCost[referenceLength];

    if ((pathLength == 0U) || !isfinite(totalCost) || (totalCost < 0.0f)) {
        return 0;
    }

    *distance = sqrtf(totalCost / (float)pathLength);
    return isfinite(*distance) ? 1 : 0;
}