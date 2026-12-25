/* Comparisons and conditional expressions of a block pointer and an
   object pointer: the common type is not looked up in the function type
   of the block.  */
/* { dg-do compile } */

__attribute__((objc_root_class))
@interface NSObject
{
  Class isa;
}
@end

typedef void (^B) (void);

int
eq (B b, id o, NSObject *n)
{
  return b == o || o != b || b == n;
}

int
ptr (B *b, id *o, NSObject **n)
{
  int r = b == o; /* { dg-warning "distinct pointer types" } */
  r += o != b; /* { dg-warning "distinct pointer types" } */
  r += b == n; /* { dg-warning "distinct pointer types" } */
  return r;
}

void
cond (B *b, id *o, int c)
{
  void *v;
  v = c ? b : o; /* { dg-warning "pointer type" } */
  v = c ? o : b; /* { dg-warning "pointer type" } */
}

/* GCC accepts these in C, unlike Clang.  Only the compiler must not fail.  */
void
cond_id (B b, id o, NSObject *n, int c)
{
  o = c ? b : o;
  o = c ? o : b;
  o = c ? b : n;
}
