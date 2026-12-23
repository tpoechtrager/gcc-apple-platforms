/* max_align_t and __BIGGEST_ALIGNMENT__ as Clang has them on Apple
   platforms: max_align_t is long double.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=c11" } */

#include <stddef.h>

struct S { char c; max_align_t m; int i; };

#if defined (__x86_64__) || defined (__i386__)
#define SIZE 16
#define ALIGN 16
#define BIGGEST 16
#elif defined (__aarch64__) || defined (__ARM_ARCH_7K__)
#define SIZE 8
#define ALIGN 8
#define BIGGEST 8
#elif defined (__arm__)
#define SIZE 8
#define ALIGN 4
#define BIGGEST 4
#endif

#ifdef SIZE
_Static_assert (__builtin_types_compatible_p (max_align_t, long double), "");
_Static_assert (sizeof (max_align_t) == SIZE, "");
_Static_assert (_Alignof (max_align_t) == ALIGN, "");
_Static_assert (offsetof (struct S, m) == ALIGN, "");
_Static_assert (sizeof (struct S) == 2 * ALIGN + SIZE, "");
_Static_assert (__BIGGEST_ALIGNMENT__ == BIGGEST, "");
#endif
