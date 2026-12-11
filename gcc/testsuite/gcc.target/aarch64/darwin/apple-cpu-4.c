/* Test that the A13 has no BF16 instructions, as in Clang.  */
/* { dg-do compile } */
/* { dg-options "-mcpu=apple-a13" } */

#ifdef __ARM_FEATURE_BF16
# error "the A13 has BF16 instructions"
#endif
