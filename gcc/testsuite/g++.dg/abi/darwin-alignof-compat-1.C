// With -fclang-abi-compat=4, alignof gives the preferred alignment of a type,
// as in Clang 4, while alignas with a type keeps the alignment of the ABI.
// They differ for i386 and 32-bit ARM.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-fclang-abi-compat=4" }

struct member_d { char c; double x; };
struct member_ll { char c; long long x; };

static_assert (alignof (double) == 8, "double");
static_assert (alignof (long long) == 8, "long long");
static_assert (alignof (double &) == 8, "reference");
static_assert (alignof (double[3]) == 8, "array");

struct as_type { char c; alignas (double) char x; };
static_assert (__builtin_offsetof (as_type, x)
	       == __builtin_offsetof (member_d, x), "alignas (double)");
struct as_value { char c; alignas (alignof (double)) char x; };
static_assert (__builtin_offsetof (as_value, x) == 8,
	       "alignas (alignof (double))");

template <class T> struct dependent
{
  static const int value = alignof (T);
  struct as_type { char c; alignas (T) char x; };
  struct as_value { char c; alignas (alignof (T)) char x; };
};
static_assert (dependent<double>::value == 8, "alignof (T)");
static_assert (__builtin_offsetof (dependent<double>::as_type, x)
	       == __builtin_offsetof (member_d, x), "alignas (T)");
static_assert (__builtin_offsetof (dependent<long long>::as_type, x)
	       == __builtin_offsetof (member_ll, x), "alignas (T)");
static_assert (__builtin_offsetof (dependent<double>::as_value, x) == 8,
	       "alignas (alignof (T))");

// A template that is instantiated through another one.
template <class T> struct nested
{
  template <class U> struct inner { char c; alignas (T) alignas (U) char x; };
};
static_assert (__builtin_offsetof (nested<double>::inner<char>, x)
	       == __builtin_offsetof (member_d, x), "alignas (T) alignas (U)");

template <class... T> struct pack { char c; alignas (T...) char x; };
static_assert (__builtin_offsetof (pack<double, long long>, x)
	       == __builtin_offsetof (member_d, x), "alignas (T...)");
