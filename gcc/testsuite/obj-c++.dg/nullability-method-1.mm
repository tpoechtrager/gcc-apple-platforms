/* Clang's nullability qualifiers without underscores in method types.  */
/* { dg-do compile } */
/* { dg-additional-options "-Wno-objc-root-class" } */

@protocol P @end
@interface Z @end

@interface A
- (nullable id)a;
+ (nonnull Z *)b;
- (void)c:(null_unspecified id)x y:(nullable Z *)y;
- (nullable id<P>)d;
- (nullable Z<P> *)e;
- (in nullable id)f;
- (nullable bycopy id)g;
- (nonnull instancetype)h;
@end

/* They are ordinary identifiers everywhere else.  */
typedef int nullable;
int nonnull;

@interface B
- (void)nullable:(int)nonnull null_unspecified:(int)nullable;
@end

void
f (nullable null_unspecified)
{
  nonnull = null_unspecified;
}

@interface C
- (nullable int)a; /* { dg-error "cannot be applied to non-pointer type" } */
- (nullable Z **)b; /* { dg-error "cannot be applied to multi-level pointer type" } */
- (nonnull id *)c; /* { dg-error "cannot be applied to multi-level pointer type" } */
@end
