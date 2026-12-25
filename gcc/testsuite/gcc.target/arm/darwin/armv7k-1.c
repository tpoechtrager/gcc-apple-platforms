/* Test that -arch armv7k selects the architecture armv7k of the Apple Watch: the
   predefined macros are those of Clang, and the platform is watchOS.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k" } */

#ifndef __ARM_ARCH_7K__
# error "__ARM_ARCH_7K__"
#endif
#if __ARM_ARCH_7K__ != 2
# error "__ARM_ARCH_7K__ is not 2"
#endif
#if __ARM_ARCH != 7 || !__ARM_ARCH_7A__
# error "not ARMv7-A"
#endif
#ifndef __ARM_PCS_VFP
# error "__ARM_PCS_VFP"
#endif
#ifdef __ARM_EABI__
# error "__ARM_EABI__"
#endif
#ifndef __ARM_DWARF_EH__
# error "__ARM_DWARF_EH__"
#endif
#ifdef __USING_SJLJ_EXCEPTIONS__
# error "__USING_SJLJ_EXCEPTIONS__"
#endif
#if !__ARM_FEATURE_IDIV || !__ARM_ARCH_EXT_IDIV__ || !__ARM_FEATURE_FMA
# error "no divide instruction or FMA"
#endif
#if !__ARM_NEON || __ARM_NEON_FP != 6 || __ARM_FP != 14
# error "not VFPv4 with NEON"
#endif
#if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ != 20000
# error "__ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#if __BIGGEST_ALIGNMENT__ != 8
# error "__BIGGEST_ALIGNMENT__"
#endif
#if __SIZEOF_POINTER__ != 4 || __SIZEOF_LONG__ != 4 || __SIZEOF_LONG_DOUBLE__ != 8
# error "sizes"
#endif

/* The types of Clang for armv7k.  */
#define SAME(a, b) __builtin_types_compatible_p (a, b)
_Static_assert (SAME (__SIZE_TYPE__, unsigned long), "size_t");
_Static_assert (SAME (__PTRDIFF_TYPE__, long), "ptrdiff_t");
_Static_assert (SAME (__INTPTR_TYPE__, long), "intptr_t");
_Static_assert (SAME (__WCHAR_TYPE__, int), "wchar_t");
_Static_assert (SAME (char, signed char) || (char) -1 < 0, "char is signed");
enum E { A };
_Static_assert (sizeof (enum E) == 4, "enum");
_Static_assert (SAME (__builtin_va_list, char *), "va_list");

int dummy;
