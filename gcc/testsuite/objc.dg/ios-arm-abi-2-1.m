/* 32-bit iOS uses the Objective-C ABI 2 and the _v0 personality, as Clang
   does.  The personality of the SjLj unwinder is not in libobjc.  */
/* { dg-do compile { target arm*-*-darwin* } } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-fobjc-exceptions" } */

__attribute__((objc_root_class))
@interface Root { int i; }
@end

@implementation Root
@end

void
f (void)
{
  @try
    {
      Root *r = 0;
      @throw r;
    }
  @catch (Root *r)
    {
    }
}

/* { dg-final { scan-assembler "_OBJC_CLASS_\\\$_Root" } } */
/* { dg-final { scan-assembler "__objc_personality_v0" } } */
/* { dg-final { scan-assembler-not "__objc_personality_sj0" } } */
/* { dg-final { scan-assembler-not "L_OBJC_ClassRefs" } } */
