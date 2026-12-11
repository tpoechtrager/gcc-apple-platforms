/* Test that the names of the S series and of cyclone are accepted, and that
   the S4 has the crypto instructions of the A12 that Clang gives it.  */
/* { dg-do compile } */
/* { dg-options "-mcpu=apple-s4 -mtune=cyclone" } */

#if !defined __ARM_FEATURE_AES || !defined __ARM_FEATURE_SHA2
# error "the S4 has no AES or SHA2 instructions"
#endif

/* { dg-final { scan-assembler "\\.arch armv8.3-a\\+crypto" } } */
