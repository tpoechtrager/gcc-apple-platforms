/* Test ARM and Thumb nested functions called through pointers from ARM and
   Thumb code, and trampolines in the order of last in first out.  */
/* { dg-do run } */
/* { dg-require-effective-target arm_thumb2_ok } */
/* { dg-options "-O1" } */
/* ld64 makes a veneer for a call from ARM code to a weak function in Thumb
   code (libgcc is Thumb for armv7) and warns that it cannot be overridden.  */
/* { dg-prune-output "direct access in function .* to global weak symbol" } */

extern void abort (void);

#define ARM __attribute__ ((target ("arm"), noinline))
#define THUMB __attribute__ ((target ("thumb"), noinline))

typedef int (*fn) (int);

int ARM call_arm (fn f, int a) { return f (a) + 1; }
int THUMB call_thumb (fn f, int a) { return f (a) + 2; }

#define OUTER(NAME, ATTR)						\
  int ATTR NAME (int x)							\
  {									\
    int count = 0;							\
    int ATTR in_arm (int a) { count++; return a + x; }			\
    int THUMB in_thumb (int a) { count += 10; return a * x; }	\
    int r = call_arm (in_arm, 1) + call_thumb (in_arm, 2)		\
	    + call_arm (in_thumb, 3) + call_thumb (in_thumb, 4);	\
    if (count != 22)							\
      abort ();								\
    return r;								\
  }

OUTER (outer_arm, ARM)
OUTER (outer_thumb, THUMB)

int
main (void)
{
  /* (1+x)+1 + (2+x)+2 + 3x+1 + 4x+2 = 9 + 9x */
  if (outer_arm (5) != 54 || outer_thumb (7) != 72)
    abort ();
  return 0;
}
