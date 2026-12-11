/* The addresses of NeXT constant string objects in the initializer of an
   array, built without constant CFStrings.  The array is output as a block,
   which needs the address of the string objects.  */
/* { dg-do compile { target { arm*-*-darwin* } } } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-mno-constant-cfstrings -miphoneos-version-min=8.0 -Wno-objc-root-class" } */

__attribute__((objc_root_class)) @interface NSConstantString
{
  void *isa;
  const char *str;
  unsigned long len;
}
@end

@implementation NSConstantString
@end

id
get (int i)
{
  id objects[2] = { @"object1", @"object2" };
  return objects[i];
}

/* { dg-final { scan-assembler "__objc_stringobj" } } */
