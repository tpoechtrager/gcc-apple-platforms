/* A header that defines the nullability qualifiers as empty macros (as the
   Darwin headers do) is valid with -fblocks.  */
/* { dg-do compile } */

#define _Nonnull
#define _Nullable
#define _Null_unspecified
#define _Nullable_result

void (^_Nonnull a) (void);
void (^_Nullable b) (void);
int *_Nonnull p;
const char *_Null_unspecified q;
void (^_Nullable_result c) (void);

void
f (void (^_Nullable cb) (int), const char *_Nonnull s)
{
  void (^_Nonnull blk) (void) = ^{ };
  blk ();
  if (cb)
    cb (1);
  (void) s;
}
