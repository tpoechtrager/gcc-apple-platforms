/* The nullability qualifiers, which Clang has as keywords, are accepted on
   block pointers and other pointers with -fblocks.  */
/* { dg-do compile } */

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
