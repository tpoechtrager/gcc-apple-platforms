/* ld reads the property list of a class when it merges a category into the
   class, so the list needs a symbol that does not start with "L", as in
   Clang.  */
/* { dg-do compile { target { *-*-darwin* && { ! ia32 } } } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "NeXT runtime only" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

@interface R
@property int a;
@end

@implementation R
@dynamic a;
@end

/* { dg-final { scan-assembler "\n_+OBJC_ClassPropList_R:" } } */
/* { dg-final { scan-assembler-not "L_OBJC_ClassPropList" } } */
