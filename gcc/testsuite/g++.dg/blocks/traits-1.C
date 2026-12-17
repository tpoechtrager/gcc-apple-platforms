// Block pointer types have identity: they work as template arguments and
// in the standard library.
// { dg-do compile { target c++11 } }

#include <type_traits>
#include <vector>

typedef void (^B) (void);
typedef int (^C) (int);

static_assert (std::is_same<std::remove_reference<B &>::type, B>::value, "");
static_assert (!std::is_same<B, void (*) (void)>::value, "");
static_assert (!std::is_same<B, C>::value, "");
static_assert (std::is_same<void (^) (void), B>::value, "");

void
f ()
{
  std::vector<B> v;
  v.push_back (nullptr);
  v.erase (v.begin (), v.end ());
}
