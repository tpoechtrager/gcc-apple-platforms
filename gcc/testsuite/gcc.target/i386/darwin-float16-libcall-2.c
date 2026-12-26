/* libgcc provides the conversions of _Float16 with the convention of Clang,
   and returns the results in %xmm0 as well for older releases of GCC.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-options "-O2 -msse2 -static-libgcc" } */
/* { dg-require-effective-target sse2_runtime } */

extern float extend (unsigned int) __asm__ ("___extendhfsf2");
extern unsigned short trunc_sf (float) __asm__ ("___truncsfhf2");
extern unsigned short trunc_df (double) __asm__ ("___truncdfhf2");
extern _Float16 old_trunc_sf (float) __asm__ ("___truncsfhf2");
extern _Float16 old_trunc_df (double) __asm__ ("___truncdfhf2");

int
main (void)
{
  volatile unsigned int bits = 0x4200;
  volatile float f = 1.5f;
  volatile double d = 2.5;

  if (extend (bits) != 3.0f)
    __builtin_abort ();
  if (trunc_sf (f) != 0x3e00 || trunc_df (d) != 0x4100)
    __builtin_abort ();
  if (old_trunc_sf (f) != (_Float16) 1.5 || old_trunc_df (d) != (_Float16) 2.5)
    __builtin_abort ();
  return 0;
}
