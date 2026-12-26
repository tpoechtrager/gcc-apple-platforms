/* { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } } */
/* { dg-options "-mabi=ilp32" } */

void *
identity (void *value)
{
  return value;
}

/* { dg-final { scan-assembler {_identity:} } } */
