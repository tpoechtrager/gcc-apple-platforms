/* The class_ro_t of targets with 32-bit pointers, arm64_32 included, has no
   reserved word: the words are flags, instanceStart, instanceSize, ivarLayout
   and name, as in Clang's output.  */
/* { dg-do compile { target { *-*-darwin* && ilp32 } } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

@interface Root { Class isa; } @end
@implementation Root @end

@interface Lay : Root { int a; } @end
@implementation Lay @end

/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_Lay:\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+L_OBJC_ClassName_Lay} } } */
