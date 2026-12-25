/* The class_ro_t of 32-bit targets has no reserved word: the name is the
   fifth word, as in Clang's output.  The words are flags, instanceStart,
   instanceSize, ivarLayout, name.  */
/* { dg-do compile { target arm*-*-darwin* } } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-fobjc-exceptions" } */

#include <objc/NSObject.h>

@interface Lay : NSObject { int a; }
@end

@implementation Lay
@end

/* { dg-final { scan-assembler "__OBJC_CLASS_RO_\\\$_Lay:\[^\n\]*\n\[ \t\]*\\.word\[ \t\]+0\[^\n\]*\n\[ \t\]*\\.word\[ \t\]+4\[^\n\]*\n\[ \t\]*\\.word\[ \t\]+8\[^\n\]*\n\[ \t\]*\\.word\[ \t\]+0\[^\n\]*\n\[ \t\]*\\.word\[ \t\]+L_OBJC_ClassName_Lay" } } */
