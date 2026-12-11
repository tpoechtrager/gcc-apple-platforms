/* Test that -mtune accepts the Apple CPU names, and that the A18 has the SME2
   and AES instructions that Clang gives it.  */
/* { dg-do compile } */
/* { dg-options "-mcpu=apple-a18 -mtune=apple-a19" } */

#if !defined __ARM_FEATURE_AES || !defined __ARM_FEATURE_SME2
# error "the A18 has no AES or SME2 instructions"
#endif

/* { dg-final { scan-assembler "\\.arch armv8.7-a\\+aes" } } */
