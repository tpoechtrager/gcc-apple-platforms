/* Test that armv7k has __fp16 and _Float16 in the IEEE format by default, as
   Clang has, and converts them with the instructions of VFPv4.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu23 -arch armv7k -O2" } */

#if !__ARM_FP16_FORMAT_IEEE
# error "__ARM_FP16_FORMAT_IEEE"
#endif

_Float16
add (_Float16 a)
{
  return a + 1;
}

__fp16
copy (__fp16 *p)
{
  return *p;
}

/* { dg-final { scan-assembler "vcvtb\\.f32\\.f16\ts0, s0" } } */
/* { dg-final { scan-assembler "vcvtb\\.f16\\.f32\ts0, s0" } } */
