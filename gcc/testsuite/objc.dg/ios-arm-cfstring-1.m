/* Constant strings of 32-bit iOS are CFStrings, as with Clang.  This
   used to crash the compiler because the CFString builtins were not set
   up for ARM.  */
/* { dg-do compile { target arm*-*-darwin* } } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */

__attribute__((objc_root_class))
@interface Root { int i; }
@end

@implementation Root
@end

const void *
f (void)
{
  return @"hello";
}

const void *
g (void)
{
  return __builtin___CFStringMakeConstantString ("x");
}

/* { dg-final { scan-assembler "__CFConstantStringClassReference" } } */
