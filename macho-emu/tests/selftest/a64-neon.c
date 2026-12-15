/* NEON: integer and single precision vectors. */
#include <arm_neon.h>
int main(void)
{
  int32x4_t a = { 1, 2, 3, 4 }, b = { 10, 20, 30, 40 };
  int32x4_t s = vaddq_s32(a, b);
  float32x4_t f = vdupq_n_f32(1.5f);
  float32x4_t g = vmulq_f32(f, vdupq_n_f32(4.0f));
  uint8x16_t m = vdupq_n_u8(3);
  if (vgetq_lane_s32(s, 0) != 11 || vgetq_lane_s32(s, 3) != 44) return 1;
  if (vgetq_lane_f32(g, 2) != 6.0f) return 2;
  if (vaddvq_u8(m) != 48) return 3;
  return 0;
}
