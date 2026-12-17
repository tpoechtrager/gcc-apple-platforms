/* Diagnostics of misuse of blocks, as in Clang.  */
/* { dg-do compile } */

typedef void (^B) (void);
typedef int (^IB) (int);

B
ret_stack (void)
{
  int x = 1;
  return ^{ (void) x; };	/* { dg-error "returning block that lives on the local stack" } */
}

B
ret_global (void)
{
  return ^{ };
}

void
conflict (void)
{
  (void) ^{ if (1) return 1; return 2.0; };	/* { dg-error "must match previous return type" } */
}

void
byref_decl (__block int p, int n)	/* { dg-error "not allowed on a nonlocal variable" } */
{
  static __block int s;		/* { dg-error "not allowed on a static local variable" } */
  __block int vla[n];		/* { dg-error "variably modified type" } */
  __block int a[3];
  a[0] = 1;
}

__block int global;		/* { dg-error "not allowed on a nonlocal variable" } */

void
captures (int n)
{
  int arr[3];
  int vla[n];
  B b1 = ^{ (void) arr[0]; };	/* { dg-error "with an array type inside block" } */
  B b2 = ^{ (void) vla[0]; };	/* { dg-error "variably modified type inside block" } */
}

void
operators (void)
{
  B b = 0, c = 0;
  if (b == c || b != 0 || b == (void *) 0 || !b)
    ;
  (void) (b < c);		/* { dg-error "invalid operands to binary expression" } */
  (void) (b - c);		/* { dg-error "invalid operands to binary expression" } */
  (void) (b + 1);		/* { dg-error "invalid operands to binary expression" } */
  (void) (b == 3);		/* { dg-error "invalid operands to binary expression" } */
  (void) *b;			/* { dg-error "indirection requires pointer operand" } */
  b++;				/* { dg-error "cannot increment or decrement" } */
}

void
types (void)
{
  void g (void);
  IB ib = ^(int a) { return a; };
  B b = ib;			/* { dg-error "incompatible pointer type|incompatible types|void \\(\\^\\)" } */
  void (*fp) (void) = b;	/* { dg-error "void \\(\\^\\)\\(void\\)" } */
}

int
unevaluated (void)
{
  char buf[512];
  int vla[sizeof (buf)];
  int (^b) (void) = ^{ return (int) sizeof (buf) + (int) sizeof (vla); };
  return b ();
}
