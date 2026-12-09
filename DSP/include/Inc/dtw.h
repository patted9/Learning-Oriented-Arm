#ifndef DTW_H
#define DTW_H

#include <stdint.h>
#include "mfcc.h"

#define DTW_MAX_FRAMES 200U

int DTW_Compute(const float sequence[][MFCC_COEFF_COUNT], uint16_t seqLength, const float reference[][MFCC_COEFF_COUNT], uint32_t referenceLength, float *distance);

#endif // DTW_H