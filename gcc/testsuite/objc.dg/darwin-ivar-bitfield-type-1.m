/* The ivar list gives a named bit-field the alignment and size of its
   declared type, as Clang does.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

typedef int i16a __attribute__ ((aligned (16)));

@interface Root { Class isa; } @end
@implementation Root @end

@interface A : Root {
  signed char b0 : 6; short b1 : 3; int b2 : 8; i16a t : 3; int p : 4 __attribute__ ((packed));
}
@end
@implementation A @end

/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.b0\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0\n[ \t]*\.(?:word|long)[ \t]+1\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.b1\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+1\n[ \t]*\.(?:word|long)[ \t]+2\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.b2\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+2\n[ \t]*\.(?:word|long)[ \t]+4\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.t\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4\n[ \t]*\.(?:word|long)[ \t]+4\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.p\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+2\n[ \t]*\.(?:word|long)[ \t]+4\n} } } */
