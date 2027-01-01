// { dg-do compile { target c++11 } }
// Where the attribute is accepted and where it is ignored.

#define EXCL __attribute__ ((exclude_from_explicit_instantiation))

#if !__has_attribute (exclude_from_explicit_instantiation)
#error "no __has_attribute"
#endif
#if !__has_cpp_attribute (clang::exclude_from_explicit_instantiation)
#error "no __has_cpp_attribute"
#endif

// Accepted without an effect, as by Clang.
EXCL void free_function () {}
template<class T> EXCL void function_template (T) {}
EXCL int variable;
struct EXCL non_member_class {};
struct C { EXCL void f (); EXCL static int i; };
[[clang::exclude_from_explicit_instantiation]] void free_function_2 ();

// As by Clang, not in the gnu namespace.
#if __has_cpp_attribute (gnu::exclude_from_explicit_instantiation)
#error "__has_cpp_attribute for gnu::"
#endif
[[gnu::exclude_from_explicit_instantiation]] void ignored (); // { dg-warning "attribute ignored" }
void parameter (EXCL int p) { EXCL int local = p; function_template (local); }

template<class T> struct S
{
  template<class U> EXCL void member_template (U) {}
  EXCL int field;		// { dg-warning "attribute ignored" }
  typedef EXCL int type;	// { dg-warning "attribute ignored" }
};

enum EXCL E { e };		// { dg-warning "attribute ignored" }

void
local ()
{
  struct EXCL L			// { dg-warning "ignored on local class" }
  {
    EXCL void f () {}		// { dg-warning "ignored on local class member" }
    struct M
    {
      EXCL void g () {}		// { dg-warning "ignored on local class member" }
    };
  };
}

template<class T> void
local_in_template ()
{
  struct L
  {
    EXCL void f () {}		// { dg-warning "ignored on local class member" }
  };
}
template void local_in_template<int> ();

struct EXCL_ARG
{
  __attribute__ ((exclude_from_explicit_instantiation (1))) void f (); // { dg-error "wrong number of arguments" }
};
