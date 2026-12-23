// { dg-do run { target *-*-darwin* } }

struct A { virtual A *self (); };
struct B : virtual A { int b; };
struct C : B { virtual C *self (); };
struct D : C { int d; virtual D *self (); };
struct Z { virtual void z () { } int zz; };
struct E : Z, virtual A, C { int e; };

A *A::self () { return this; }
C *C::self () { return this; }
D *D::self () { return this; }

__attribute__((noipa)) void
check (A *a, B *b, C *c)
{
  if (a->self () != a || b->self () != static_cast<A *> (b) || c->self () != c)
    __builtin_abort ();
}

int
main ()
{
  C c;
  D d;
  E e;
  check (&c, &c, &c);
  check (&d, &d, &d);
  check (&e, &e, &e);
  if (d.self () != &d)
    __builtin_abort ();
}
