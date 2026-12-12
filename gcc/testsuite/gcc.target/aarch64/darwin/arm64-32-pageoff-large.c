/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O2" } */

int local[1048577];

int *
large_offset (void)
{
  return local + 1048576;
}

/* { dg-final { scan-assembler {add\s+x[0-9]+, x[0-9]+, _local@PAGEOFF[;\n]} } } */
/* { dg-final { scan-assembler {add\s+w[0-9]+, w[0-9]+, 4194304\M} } } */
