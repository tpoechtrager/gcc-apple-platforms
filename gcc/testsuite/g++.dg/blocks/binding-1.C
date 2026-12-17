// A block cannot use a structured binding of the enclosing function
// (Clang rejects it in every language mode); the block can declare its own.
// { dg-do compile { target c++17 } }

struct S { int i; int j; };
void run (void (^) ());

void
t1 ()
{
  auto [i, j] = S{1, 2};
  run (^{ (void) j; });		// { dg-error "reference to local binding 'j'" }
}

void
t2 ()
{
  S s{1, 2};
  auto &[i, j] = s;
  run (^{ (void) i; });		// { dg-error "reference to local binding 'i'" }
}

void
t3 ()
{
  int a[2] = {1, 2};
  auto [x, y] = a;
  run (^{ (void) y; });		// { dg-error "reference to local binding 'y'" }
}

void
t4 ()
{
  run (^{ auto [i, j] = S{1, 2}; (void) i; (void) j; });
}
