/* { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } } */
/* { dg-options "-std=gnu11 -mwatchos-version-min=10.2" } */

#if !defined (__ILP32__) || !defined (_ILP32) \
    || defined (__LP64__) || defined (_LP64) \
    || !defined (__ARM64_ARCH_8_32__) || defined (__ARM64_ARCH_8__) \
    || !defined (__arm64__) || !defined (__aarch64__) || !defined (__MACH__)
#error incorrect arm64_32 architecture macros
#endif

#define CHECK_LAYOUT(T, S, A) \
  _Static_assert (sizeof (T) == (S) && _Alignof (T) == (A), #T)
#define CHECK_TYPE(T, U) \
  _Static_assert (__builtin_types_compatible_p (T, U), #T)

CHECK_LAYOUT (_Bool, 1, 1);
CHECK_LAYOUT (char, 1, 1);
CHECK_LAYOUT (signed char, 1, 1);
CHECK_LAYOUT (unsigned char, 1, 1);
CHECK_LAYOUT (short, 2, 2);
CHECK_LAYOUT (unsigned short, 2, 2);
CHECK_LAYOUT (int, 4, 4);
CHECK_LAYOUT (unsigned int, 4, 4);
CHECK_LAYOUT (long, 4, 4);
CHECK_LAYOUT (unsigned long, 4, 4);
CHECK_LAYOUT (long long, 8, 8);
CHECK_LAYOUT (unsigned long long, 8, 8);
CHECK_LAYOUT (__int128, 16, 16);
CHECK_LAYOUT (unsigned __int128, 16, 16);
CHECK_LAYOUT (void *, 4, 4);
CHECK_LAYOUT (void (*) (void), 4, 4);
CHECK_LAYOUT (__fp16, 2, 2);
CHECK_LAYOUT (_Float16, 2, 2);
CHECK_LAYOUT (float, 4, 4);
CHECK_LAYOUT (double, 8, 8);
CHECK_LAYOUT (long double, 8, 8);
CHECK_LAYOUT (__builtin_va_list, 4, 4);

CHECK_TYPE (__SIZE_TYPE__, unsigned long);
CHECK_TYPE (__PTRDIFF_TYPE__, long);
CHECK_TYPE (__INTPTR_TYPE__, long);
CHECK_TYPE (__UINTPTR_TYPE__, unsigned long);
CHECK_TYPE (__INT32_TYPE__, int);
CHECK_TYPE (__UINT32_TYPE__, unsigned int);
CHECK_TYPE (__INT64_TYPE__, long long);
CHECK_TYPE (__UINT64_TYPE__, unsigned long long);
CHECK_TYPE (__INTMAX_TYPE__, long long);
CHECK_TYPE (__UINTMAX_TYPE__, unsigned long long);
CHECK_TYPE (__WCHAR_TYPE__, int);
CHECK_TYPE (__WINT_TYPE__, int);
CHECK_TYPE (__builtin_va_list, char *);

_Static_assert ((char) -1 < 0, "plain char is signed");
_Static_assert (__LDBL_MANT_DIG__ == __DBL_MANT_DIG__, "long double format");
_Static_assert (__BIGGEST_ALIGNMENT__ == 8, "default alignment macro");
_Static_assert (__ARM_ALIGN_MAX_STACK_PWR == 4, "stack alignment exponent");
