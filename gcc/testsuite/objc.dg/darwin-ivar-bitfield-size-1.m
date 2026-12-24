/* The instance size of a class reaches past its last bit-field, and the
   ivars of a subclass start at the next byte, or after the padding to 32
   bits that 32-bit ARM adds behind a trailing bit-field.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

@interface Root { Class isa; } @end
@implementation Root @end

@interface A : Root { void *p; unsigned f : 1; } @end
@implementation A @end

@interface B : A { @public unsigned g : 2; char c; } @end
@implementation B @end

@interface C : Root { char c; int a : 3; int b : 7; } @end
@implementation C @end

@interface D : Root { unsigned f : 1; char c; } @end
@implementation D @end

/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_A:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+17(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_A:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+12(?![0-9])} { target { ! lp64 } } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_B:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+17(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+19(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_B:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+12(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+14(?![0-9])} { target { ! lp64 } } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_C:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+11(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_C:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])} { target { ! lp64 } } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_D:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+10(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_D:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+6(?![0-9])} { target { ! lp64 } } } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_B.g:[^\n]*\n[ \t]*\.(?:quad|word|long)[ \t]+17(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {_OBJC_IVAR_\$_B.g:[^\n]*\n[ \t]*\.(?:quad|word|long)[ \t]+12(?![0-9])} { target { ! lp64 } } } } */
