/* Clang's nullability qualifiers are accepted without the leading
   underscores, as the Foundation headers use them, and ignored.  */
/* { dg-do compile } */

typedef struct _NSZone NSZone;

@interface Object
- (id) copyWithZone: (nullable NSZone *) zone;
- (nonnull id) a: (null_unspecified id) x b: (nullable id) y;
- (null_resettable id) c;
- (nonnull id) d: (nonnull id) x;
@end
