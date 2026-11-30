/* Software float math for the PSX wrestling build (no libm in PSn00bSDK). */
#include "math.h"

#define WR_PI 3.14159265358979f

float fabsf(float x) { return x < 0.0f ? -x : x; }

float sqrtf(float x) {
    if (x <= 0.0f) return 0.0f;
    float r = x > 1.0f ? x * 0.5f : 1.0f;
    for (int i = 0; i < 18; i++) r = 0.5f * (r + x / r);
    return r;
}

float sinf(float x) {
    while (x > WR_PI) x -= WR_PI * 2.0f;
    while (x < -WR_PI) x += WR_PI * 2.0f;
    float x2 = x * x;
    return x * (1.0f - x2 / 6.0f + x2 * x2 / 120.0f - x2 * x2 * x2 / 5040.0f
                + x2 * x2 * x2 * x2 / 362880.0f);
}

float cosf(float x) { return sinf(x + WR_PI * 0.5f); }

float atan2f(float y, float x) {
    if (x == 0.0f && y == 0.0f) return 0.0f;
    float ax = fabsf(x), ay = fabsf(y);
    float a = ay < ax ? ay / ax : ax / ay;
    float s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax) r = WR_PI * 0.5f - r;
    if (x < 0.0f) r = WR_PI - r;
    return y < 0.0f ? -r : r;
}
