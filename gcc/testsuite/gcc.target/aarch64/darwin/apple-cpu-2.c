/* Test that the A7 has no CRC32 instructions, as in Clang.  */
/* { dg-do compile } */
/* { dg-options "-mcpu=apple-a7" } */

#ifdef __ARM_FEATURE_CRC32
# error "the A7 has CRC32 instructions"
#endif
