/* The captured variables of a block literal have the alignment and the
   order that Clang gives them, which differs from the layout of a
   structure: long long and double are aligned to 8 although the ABI aligns
   them to 4 in a structure (32-bit ARM), and a smaller variable fills the gap
   behind the 20 bytes of the header.  The size in the descriptor is the end
   of the last variable.  */
/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-std=gnu11 -O0" } */

typedef void (^B) (void);
typedef float v2f __attribute__ ((vector_size (8)));
typedef float v4f __attribute__ ((vector_size (16)));
void use (B);

/* char at 20, long long at 24.  */
void
f1 (char c, long long l)
{
  use (^{ (void) c; (void) l; });
}

/* int at 20, long long at 24, double at 32, float at 40, short at 44, char
   at 46.  */
void
f2 (char c, short s, int i, long long l, double d, float f)
{
  use (^{ (void) c; (void) s; (void) i; (void) l; (void) d; (void) f; });
}

/* float at 20, vector of 16 bytes at 32, vector of 8 bytes at 48.  */
void
f3 (float f, v2f v, v4f w)
{
  use (^{ (void) f; (void) v; (void) w; });
}

/* { dg-final { scan-assembler "\\.long\\t0\\n\\t\\.long\\t32\\n\\t\\.long\\tl\\.str" } } */
/* { dg-final { scan-assembler "\\.long\\t0\\n\\t\\.long\\t47\\n\\t\\.long\\tl\\.str" } } */
/* { dg-final { scan-assembler "\\.long\\t0\\n\\t\\.long\\t56\\n\\t\\.long\\tl\\.str" } } */
