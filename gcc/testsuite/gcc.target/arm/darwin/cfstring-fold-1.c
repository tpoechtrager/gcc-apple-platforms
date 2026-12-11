/* __builtin___CFStringMakeConstantString, which CFSTR expands to, is folded
   into a constant CFString object at any optimization level.  */
/* { dg-do compile { target arm*-*-darwin* } } */
/* { dg-options "-O2" } */

const void *
f (void)
{
  return __builtin___CFStringMakeConstantString ("hello");
}

/* { dg-final { scan-assembler "__CFConstantStringClassReference" } } */
