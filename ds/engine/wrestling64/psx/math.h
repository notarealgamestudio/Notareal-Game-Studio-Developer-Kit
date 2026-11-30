/* Minimal float math for the PSX build. PSn00bSDK ships no libm, so these are
 * compact software approximations: enough for the ring renderer and AI angles. */
#ifndef WR64_PSX_MATH_H
#define WR64_PSX_MATH_H

float fabsf(float x);
float sqrtf(float x);
float sinf(float x);
float cosf(float x);
float atan2f(float y, float x);

#endif
