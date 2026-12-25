/* Unnamed bit-fields are not in the ivar list and not in its count, but
   they are ivars of the class for instanceStart and instanceSize.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

@interface Root { Class isa; } @end
@implementation Root @end

@interface A : Root { int a; int :0; } @end
@implementation A @end

@interface B : Root { int :3; int b; int :4; } @end
@implementation B @end

@interface C : Root { signed char :5; } @end
@implementation C @end

/* { dg-final { scan-assembler {__OBJC_InstanceIvars_A:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+(?:32|20)(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+1(?![0-9])} } } */
/* { dg-final { scan-assembler {__OBJC_InstanceIvars_B:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+(?:32|20)(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+1(?![0-9])} } } */
/* { dg-final { scan-assembler-not {__OBJC_InstanceIvars_C:} } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_A:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+12(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_A:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])} { target { ! lp64 } } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_B:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+17(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_B:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+16(?![0-9])} { target { ! lp64 } } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_C:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+9(?![0-9])} { target lp64 } } } */
/* { dg-final { scan-assembler {__OBJC_CLASS_RO_\$_C:[^\n]*\n[ \t]*\.(?:word|long)[ \t]+0[^\n]*\n[ \t]*\.(?:word|long)[ \t]+4(?![0-9])[^\n]*\n[ \t]*\.(?:word|long)[ \t]+8(?![0-9])} { target { ! lp64 } } } } */
