/* A protocol that is declared but not used in an expression does not make
   the object reference the Protocol class.  Clang does not reference it,
   and the iOS dyld cannot resolve _OBJC_CLASS_$_Protocol from the shared
   cache.  */
/* { dg-do compile { target { arm*-*-darwin* aarch64*-*-darwin* } } } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-miphoneos-version-min=8.0 -Wno-objc-root-class" } */

@protocol Named
- (int) name;
@end

@interface Impl
- (int) name;
@end

@implementation Impl
- (int) name { return 1; }
@end

/* { dg-final { scan-assembler-not "_OBJC_CLASS_\\\$_Protocol" } } */
