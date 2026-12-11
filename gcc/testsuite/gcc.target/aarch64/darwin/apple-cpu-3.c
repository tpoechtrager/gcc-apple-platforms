/* Test that the A13 has the AES, SHA3 and FP16FML instructions that Clang
   gives it.  */
/* { dg-do compile } */
/* { dg-options "-mcpu=apple-a13" } */

#if !defined __ARM_FEATURE_AES || !defined __ARM_FEATURE_SHA3 \
    || !defined __ARM_FEATURE_FP16_FML
# error "the A13 has no AES, SHA3 or FP16FML instructions"
#endif

/* { dg-final { scan-assembler "\\.arch armv8.4-a\\+aes\\+sha3" } } */
