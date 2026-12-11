/* Test that the Apple CPU names of Clang are accepted, and that the A7 has
   the AES and SHA2 instructions that Clang gives it.  */
/* { dg-do compile } */
/* { dg-options "-mcpu=apple-a7" } */

#if !defined __ARM_FEATURE_AES || !defined __ARM_FEATURE_SHA2
# error "the A7 has no AES or SHA2 instructions"
#endif

/* { dg-final { scan-assembler "\\.arch armv8-a\\+crypto" } } */
