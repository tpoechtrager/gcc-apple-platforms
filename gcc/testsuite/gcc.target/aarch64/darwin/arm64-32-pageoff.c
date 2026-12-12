/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O2" } */

int local[2] = { 1 };

int *
local_address (void)
{
  return local;
}

int *
small_offset (void)
{
  return local + 1;
}

/* { dg-final { scan-assembler-times {adrp\s+x[0-9]+, _local@PAGE\M} 2 } } */
/* { dg-final { scan-assembler {add\s+x[0-9]+, x[0-9]+, _local@PAGEOFF[;\n]} } } */
/* { dg-final { scan-assembler {add\s+x[0-9]+, x[0-9]+, _local@PAGEOFF\+4\M} } } */
