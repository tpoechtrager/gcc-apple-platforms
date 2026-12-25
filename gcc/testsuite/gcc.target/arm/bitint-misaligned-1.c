/* The limbs of a large _BitInt bit-field in a packed structure are not
   aligned to 4 bytes, and the memory accesses must not claim that they are,
   or ldrd and strd can be used for them.  */
/* { dg-do compile { target bitint } } */
/* { dg-require-effective-target arm_thumb2_ok } */
/* { dg-options "-std=gnu23 -O2 -mthumb -fdump-rtl-expand" } */

struct __attribute__((packed)) T { _BitInt(156) a : 2; unsigned _BitInt(156) b : 135; _BitInt(156) c : 2; };

void use (struct T *);

void
array (unsigned _BitInt(135) x)
{
  struct T r[12];
  for (int i = 0; i < 12; ++i)
    r[i].b = x;
  use (r);
}

/* { dg-final { scan-rtl-dump-not "VIEW_CONVERT_EXPR<unsigned int\\\[5\\\]>\[^\n\]* S4 A32\\\]" "expand" } } */
/* { dg-final { scan-rtl-dump "VIEW_CONVERT_EXPR<unsigned int\\\[5\\\]>" "expand" } } */
