/* Test calls between ARM and Thumb functions of one file: direct calls,
   calls through function pointers, sibling calls, switches with jump tables,
   variable arguments and setjmp/longjmp.  */
/* { dg-do run } */
/* { dg-require-effective-target arm_thumb2_ok } */
/* { dg-options "-O2" } */

extern void abort (void);

#define ARM __attribute__ ((target ("arm"), noinline))
#define THUMB __attribute__ ((target ("thumb"), noinline))

int ARM arm_add (int a, int b) { return a + b; }
int THUMB thumb_add (int a, int b) { return a + b; }

int (*volatile fp[2]) (int, int) = { arm_add, thumb_add };

/* Sibling calls across the modes.  */
int ARM arm_tail (int a, int b) { return thumb_add (a, b); }
int THUMB thumb_tail (int a, int b) { return arm_add (a, b); }

/* Jump tables in both modes.  */
#define SW(NAME, ATTR)							\
  int ATTR NAME (int x)							\
  {									\
    switch (x)								\
      {									\
      case 0: return 10; case 1: return 21; case 2: return 32;		\
      case 3: return 43; case 4: return 54; case 5: return 65;		\
      case 6: return 76; case 7: return 87; case 8: return 98;		\
      default: return -1;						\
      }									\
  }
SW (arm_switch, ARM)
SW (thumb_switch, THUMB)

int ARM
arm_sum (int n, ...)
{
  __builtin_va_list ap;
  int i, s = 0;
  __builtin_va_start (ap, n);
  for (i = 0; i < n; i++)
    s += __builtin_va_arg (ap, int);
  __builtin_va_end (ap);
  return s;
}

int THUMB
thumb_sum (int n, ...)
{
  __builtin_va_list ap;
  int i, s = 0;
  __builtin_va_start (ap, n);
  for (i = 0; i < n; i++)
    s += __builtin_va_arg (ap, int);
  __builtin_va_end (ap);
  return s;
}

/* Both sides of a longjmp.  */
void *buf[5];

void ARM
arm_jump (void)
{
  __builtin_longjmp (buf, 1);
}

void THUMB
thumb_jump (void)
{
  __builtin_longjmp (buf, 1);
}

int THUMB
thumb_catch (int use_arm)
{
  if (__builtin_setjmp (buf) == 0)
    {
      if (use_arm)
	arm_jump ();
      else
	thumb_jump ();
      abort ();
    }
  return 1;
}

int ARM
arm_catch (int use_arm)
{
  if (__builtin_setjmp (buf) == 0)
    {
      if (use_arm)
	arm_jump ();
      else
	thumb_jump ();
      abort ();
    }
  return 1;
}

int
main (void)
{
  int i;

  for (i = 0; i < 2; i++)
    if (fp[i] (i, 40) != 40 + i)
      abort ();
  if (arm_tail (1, 2) != 3 || thumb_tail (3, 4) != 7)
    abort ();
  for (i = -1; i < 10; i++)
    if (arm_switch (i) != thumb_switch (i)
	|| (i >= 0 && i < 9 && arm_switch (i) != 10 + 11 * i + (i ? 0 : 0)
	    && arm_switch (i) != 10 + 11 * i))
      abort ();
  if (arm_sum (3, 1, 2, 3) != 6 || thumb_sum (4, 1, 2, 3, 4) != 10)
    abort ();
  if (!thumb_catch (0) || !thumb_catch (1) || !arm_catch (0) || !arm_catch (1))
    abort ();
  return 0;
}
