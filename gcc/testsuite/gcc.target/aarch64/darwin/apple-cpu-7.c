/* Test that the A12, the default CPU of iOS 26, has the AES, SHA2 and FP16
   instructions that the CPUs before it have.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=26.0" } */

#if !defined __ARM_FEATURE_AES || !defined __ARM_FEATURE_SHA2 \
    || !defined __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
# error "the A12 has no AES, SHA2 or FP16 instructions"
#endif

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
