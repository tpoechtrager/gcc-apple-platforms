/* On the stack, a named complex floating-point argument is packed like the
   two scalars it consists of.  A complex integer takes whole slots of
   8 bytes.  Call each function through a type that spells the arguments the
   other way, so that a difference in the layout is visible.  */
/* { dg-do run } */
/* { dg-options "-O2" } */

#define FILL_TYPES long, long, long, long, long, long, long, long, \
  double, double, double, double, double, double, double, double
#define FILL long, long, long, long, long, long, long, long, \
  double a, double, double, double, double, double, double, double
#define FILL_ARGS 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0

__attribute__ ((noipa)) void
take_complex (FILL, int i, _Complex float f, char c, _Complex _Float16 h,
	      char d, _Complex int n, char e)
{
  if (i != 1 || __real__ f != 2 || __imag__ f != 3 || c != 4
      || __real__ h != 5 || __imag__ h != 6 || d != 7
      || __real__ n != 8 || __imag__ n != 9 || e != 10)
    __builtin_abort ();
}

__attribute__ ((noipa)) void
take_scalars (FILL, int i, float fr, float fi, char c, _Float16 hr,
	      _Float16 hi, char d, long long n, char e)
{
  if (i != 1 || fr != 2 || fi != 3 || c != 4 || hr != 5 || hi != 6 || d != 7
      || n != 0x900000008 || e != 10)
    __builtin_abort ();
}

typedef void complex_fn (FILL_TYPES, int, _Complex float, char,
			 _Complex _Float16, char, _Complex int, char);
typedef void scalar_fn (FILL_TYPES, int, float, float, char, _Float16,
			_Float16, char, long long, char);

__attribute__ ((noipa)) void
call (complex_fn *as_complex, scalar_fn *as_scalars)
{
  _Complex float f;
  _Complex _Float16 h;
  _Complex int n;

  __real__ f = 2;
  __imag__ f = 3;
  __real__ h = 5;
  __imag__ h = 6;
  __real__ n = 8;
  __imag__ n = 9;
  as_complex (FILL_ARGS, 1, f, 4, h, 7, n, 10);
  as_scalars (FILL_ARGS, 1, 2, 3, 4, 5, 6, 7, 0x900000008, 10);
}

int
main (void)
{
  call ((complex_fn *) take_scalars, (scalar_fn *) take_complex);
  return 0;
}
