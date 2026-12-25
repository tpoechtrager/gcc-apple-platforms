// The nullability qualifiers, which Clang has as keywords, are accepted on
// block pointers and other pointers with -fblocks.
// { dg-do compile { target c++11 } }

void (^_Nonnull a) ();
void (^_Nullable b) ();
int *_Nonnull p;
const char *_Null_unspecified q;
void (^_Nullable_result c) ();

void
f (void (^_Nullable cb) (int), const char *_Nonnull s)
{
  void (^_Nonnull blk) () = ^{ };
  blk ();
  if (cb)
    cb (1);
  (void) s;
}
