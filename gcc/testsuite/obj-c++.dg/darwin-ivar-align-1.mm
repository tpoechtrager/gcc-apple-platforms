/* The ivar list gives an ivar the alignment of its type, whatever the
   declaration says, and aligns a double or a long long to 8 bytes unless an
   attribute aligns the type, as Clang does.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

typedef int i16a __attribute__ ((aligned (16)));
typedef double d4a __attribute__ ((aligned (4)));

@interface Root { Class isa; } @end
@implementation Root @end

@interface A : Root {
  int a __attribute__ ((aligned (16))); int p __attribute__ ((packed)); i16a t;
  double d; long long l; double da[2]; _Complex double cd; d4a td;
}
@end
@implementation A @end

/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.a\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+2\n[ \t]*\.(?:word|long)[ \t]+4\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.p\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+2\n[ \t]*\.(?:word|long)[ \t]+4\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.t\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4\n[ \t]*\.(?:word|long)[ \t]+4\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.d\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+3\n[ \t]*\.(?:word|long)[ \t]+8\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.l\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+3\n[ \t]*\.(?:word|long)[ \t]+8\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.da\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+3\n[ \t]*\.(?:word|long)[ \t]+16\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.cd\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+3\n[ \t]*\.(?:word|long)[ \t]+16\n} } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_A\.td\n[^\n]*\n[^\n]*\n[ \t]*\.(?:word|long)[ \t]+2\n[ \t]*\.(?:word|long)[ \t]+8\n} } } */
