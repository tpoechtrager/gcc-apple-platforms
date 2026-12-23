// Test that a class whose size is that of its virtual table pointer is nearly
// empty, so that it can be a primary virtual base, as in Clang.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof" }

struct Empty { };
struct Base : Empty
{
  [[no_unique_address]] Empty e;
  virtual void f ();
};
struct Derived : virtual Base { };
static_assert (sizeof (Derived) == 3 * sizeof (void *), "Derived");

struct Small { [[no_unique_address]] Empty e; virtual void f (); };
struct DSmall : virtual Small { };
static_assert (sizeof (DSmall) == sizeof (void *), "DSmall");
