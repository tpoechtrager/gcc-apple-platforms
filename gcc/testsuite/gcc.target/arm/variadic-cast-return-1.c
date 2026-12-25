/* A call through a non-variadic function type to a function that is declared
   variadic takes the result from the VFP registers, as the type of the call
   says.  */
/* { dg-do compile } */
/* { dg-require-effective-target arm_hf_eabi } */
/* { dg-options "-O2 -w" } */

extern float get_f (int, ...);
extern double get_d (int, ...);

float f;
double d;

void
test (void)
{
  f = ((float (*) (int)) get_f) (1);
  d = ((double (*) (int)) get_d) (2);
}

/* { dg-final { scan-assembler {vstr\.32[\t ]+s0,} } } */
/* { dg-final { scan-assembler {vstr\.64[\t ]+d0,} } } */
