/* A class without ivars has the instance size of its superclass as
   instanceStart and instanceSize, also in Objective-C++.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

@interface Root { Class isa; } @end
@implementation Root @end

@interface A : Root @end
@implementation A @end

@interface B : A { char c; } @end
@implementation B @end

@interface C : B @end
@implementation C @end

/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_A:\n[ \t]*\.(?:word|long)[ \t]+[0-9]+\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_A:\n[ \t]*\.(?:word|long)[ \t]+[0-9]+\n[ \t]*\.(?:word|long)[ \t]+4(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4(?![0-9])} { target { ! lp64 } } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_C:\n[ \t]*\.(?:word|long)[ \t]+[0-9]+\n[ \t]*\.(?:word|long)[ \t]+9(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+9(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_C:\n[ \t]*\.(?:word|long)[ \t]+[0-9]+\n[ \t]*\.(?:word|long)[ \t]+5(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+5(?![0-9])} { target { ! lp64 } } } } */
