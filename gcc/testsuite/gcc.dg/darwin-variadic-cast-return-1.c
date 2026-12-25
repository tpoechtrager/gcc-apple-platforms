/* A call through a non-variadic function type to a function that is declared
   variadic returns its value where the type of the call says.  This is
   undefined in C, but objc_msgSend is declared and called like this.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-options "-w" } */

typedef struct { float v[4]; } hfa4;
typedef struct { double v[2]; } hfa2;
typedef float v2sf __attribute__ ((vector_size (8)));

#define STR2(x) #x
#define STR(x) STR2 (x)
#define ALIAS(name) __asm__ (STR (__USER_LABEL_PREFIX__) name)

/* The callees are not variadic.  The callers see them through a variadic
   declaration of the same symbol.  */
__attribute__ ((noipa)) float impl_f (int x) { return x + 1.5f; }
__attribute__ ((noipa)) double impl_d (int x) { return x + 2.25; }
__attribute__ ((noipa)) hfa4 impl_h4 (int x) { return (hfa4) {{ x, 2, 3, 4 }}; }
__attribute__ ((noipa)) hfa2 impl_h2 (int x) { return (hfa2) {{ x, 5 }}; }
__attribute__ ((noipa)) v2sf impl_v (int x) { return (v2sf) { x, 6 }; }

extern float var_f (int, ...) ALIAS ("impl_f");
extern double var_d (int, ...) ALIAS ("impl_d");
extern hfa4 var_h4 (int, ...) ALIAS ("impl_h4");
extern hfa2 var_h2 (int, ...) ALIAS ("impl_h2");
extern v2sf var_v (int, ...) ALIAS ("impl_v");

__attribute__ ((noipa)) float
tail_f (void)
{
  return ((float (*) (int)) var_f) (1);
}

__attribute__ ((noipa)) hfa4
tail_h4 (void)
{
  return ((hfa4 (*) (int)) var_h4) (1);
}

int
main (void)
{
  if (((float (*) (int)) var_f) (1) != 2.5f)
    __builtin_abort ();
  if (((double (*) (int)) var_d) (1) != 3.25)
    __builtin_abort ();
  hfa4 a = ((hfa4 (*) (int)) var_h4) (7);
  if (a.v[0] != 7 || a.v[3] != 4)
    __builtin_abort ();
  hfa2 b = ((hfa2 (*) (int)) var_h2) (8);
  if (b.v[0] != 8 || b.v[1] != 5)
    __builtin_abort ();
  v2sf c = ((v2sf (*) (int)) var_v) (9);
  if (c[0] != 9 || c[1] != 6)
    __builtin_abort ();
  if (tail_f () != 2.5f || tail_h4 ().v[3] != 4)
    __builtin_abort ();
  return 0;
}
