/* Size and alignment of _Atomic aggregates as Clang has them on Darwin: the
   next power of two, up to the width of the atomic operations.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=gnu11" } */

#define O(S, M) __builtin_offsetof (struct S, M)

struct A1 { char c[1]; };
struct A3 { char c[3]; };
struct A5 { char c[5]; };
struct A6 { short s[3]; };
struct A12 { int i[3]; };
struct A16 { char c[16]; };
struct A17 { char c[17]; };
struct E {};
union U { char c[3]; };
typedef _Atomic struct A3 atomic_a3;

struct S { char c; _Atomic struct A3 a; int i; };
struct T { char c; _Atomic struct A5 a[2]; int i; };

_Static_assert (sizeof (_Atomic struct A1) == 1, "");
_Static_assert (_Alignof (_Atomic struct A1) == 1, "");
_Static_assert (sizeof (_Atomic struct A3) == 4, "");
_Static_assert (_Alignof (_Atomic struct A3) == 4, "");
_Static_assert (sizeof (_Atomic struct A5) == 8, "");
_Static_assert (_Alignof (_Atomic struct A5) == 8, "");
_Static_assert (sizeof (_Atomic struct A6) == 8, "");
_Static_assert (_Alignof (_Atomic struct A6) == 8, "");
_Static_assert (sizeof (_Atomic struct A16) == 16, "");
_Static_assert (sizeof (_Atomic struct A17) == 17, "");
_Static_assert (_Alignof (_Atomic struct A17) == 1, "");
_Static_assert (sizeof (_Atomic struct E) == 1, "");
_Static_assert (_Alignof (_Atomic struct E) == 1, "");
_Static_assert (sizeof (_Atomic union U) == 4, "");
_Static_assert (_Alignof (_Atomic union U) == 4, "");
_Static_assert (sizeof (_Atomic _Complex float) == 8, "");
_Static_assert (_Alignof (_Atomic _Complex float) == 8, "");
_Static_assert (sizeof (_Atomic _Complex double) == 16, "");
_Static_assert (sizeof (atomic_a3) == 4, "");
_Static_assert (sizeof (struct A3) == 3, "");
_Static_assert (O (S, i) == 8, "");
_Static_assert (sizeof (struct S) == 12, "");
_Static_assert (O (T, a) == 8, "");
_Static_assert (O (T, i) == 24, "");
#if defined (__x86_64__)
_Static_assert (sizeof (_Atomic struct A12) == 16, "");
_Static_assert (_Alignof (_Atomic struct A12) == 16, "");
_Static_assert (_Alignof (_Atomic struct A16) == 16, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 16, "");
#elif defined (__i386__)
_Static_assert (sizeof (_Atomic struct A12) == 12, "");
_Static_assert (_Alignof (_Atomic struct A12) == 4, "");
_Static_assert (_Alignof (_Atomic struct A16) == 1, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 4, "");
#elif defined (__aarch64__) && defined (__LP64__)
_Static_assert (sizeof (_Atomic struct A12) == 16, "");
_Static_assert (_Alignof (_Atomic struct A12) == 16, "");
_Static_assert (_Alignof (_Atomic struct A16) == 16, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 16, "");
#elif defined (__aarch64__)
_Static_assert (sizeof (_Atomic struct A12) == 16, "");
_Static_assert (_Alignof (_Atomic struct A12) == 16, "");
_Static_assert (_Alignof (_Atomic struct A16) == 16, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 16, "");
#elif defined (__ARM_ARCH_7K__)
_Static_assert (sizeof (_Atomic struct A12) == 12, "");
_Static_assert (_Alignof (_Atomic struct A12) == 4, "");
_Static_assert (_Alignof (_Atomic struct A16) == 1, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 8, "");
#elif defined (__arm__)
_Static_assert (sizeof (_Atomic struct A12) == 12, "");
_Static_assert (_Alignof (_Atomic struct A12) == 4, "");
_Static_assert (_Alignof (_Atomic struct A16) == 1, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 4, "");
#endif

/* GCC also accepts _Atomic on a type that is completed later.  */
struct L;
extern _Atomic struct L *pl;
struct L { char c[7]; };
_Static_assert (sizeof (*pl) == 8, "");
_Static_assert (_Alignof (__typeof__ (*pl)) == 8, "");
