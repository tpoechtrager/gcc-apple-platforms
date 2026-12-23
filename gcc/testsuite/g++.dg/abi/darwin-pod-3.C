// Test which classes with a member or base that is copied from a non-const
// reference are PODs on Darwin, with the rules of C++11 that Clang uses on
// arm64, arm64_32 and armv7k.  The values are those of Clang 23.
// { dg-do compile { target { *-apple-* && c++11 } } }
// { dg-options "-Wno-invalid-offsetof -Wno-defaulted-function-deleted" }

#define A16 struct __attribute__ ((aligned (16)))

template <class T> struct X : T { char c; };

// The offset of X<T>::c is 16 if T is a POD, else c is in the tail padding.
#if defined __aarch64__ || defined __ARM_ARCH_7K__
#define CHECK(T, POD) \
  static_assert ((__builtin_offsetof (X<T>, c) == 16) == (POD), #T)
#else
#define CHECK(T, POD) static_assert (true, #T)
#endif

struct N { N &operator= (N &) = default; };
struct K { K () = default; K (K &) = default; };

A16 base : N { bool f; };
CHECK (base, false);
A16 kbase : K { bool f; };
CHECK (kbase, false);
A16 arr { N m[2]; bool f; };
CHECK (arr, false);
struct Mid { N m; ~Mid () = default; };
A16 mid { Mid m; bool f; };
CHECK (mid, false);
A16 un { union { N m; int i; }; bool f; };
CHECK (un, false);
A16 b_dctor { N m; bool f; b_dctor () = default; };
CHECK (b_dctor, false);
A16 n_tmpl
{
  N m;
  bool f;
  template <class U> n_tmpl (U);
  n_tmpl () = default;
};
CHECK (n_tmpl, false);
A16 g_ma { N m; bool f; g_ma &operator= (g_ma &&) = default; };
CHECK (g_ma, false);
A16 k_cc { K m; bool f; k_cc () = default; k_cc (k_cc &&) = default; };
CHECK (k_cc, false);
A16 own_c { N m; bool f; own_c &operator= (const own_c &) = default; };
CHECK (own_c, false);
A16 kown_c
{
  K m;
  bool f;
  kown_c () = default;
  kown_c (const kown_c &) = default;
};
CHECK (kown_c, false);
A16 own_n { N m; bool f; own_n &operator= (own_n &) = default; };
CHECK (own_n, true);
A16 kown_n { K m; bool f; kown_n () = default; kown_n (kown_n &) = default; };
CHECK (kown_n, true);
A16 c_cctor
{
  N m;
  bool f;
  c_cctor () = default;
  c_cctor (const c_cctor &) = default;
};
CHECK (c_cctor, true);
A16 e_dtor { N m; bool f; ~e_dtor () = default; };
CHECK (e_dtor, true);
A16 f_mv { N m; bool f; f_mv () = default; f_mv (f_mv &&) = default; };
CHECK (f_mv, true);
A16 i_asg
{
  K m;
  bool f;
  i_asg () = default;
  i_asg &operator= (const i_asg &) = default;
};
CHECK (i_asg, true);
A16 j_ma
{
  K m;
  bool f;
  j_ma () = default;
  j_ma &operator= (j_ma &&) = default;
};
CHECK (j_ma, true);
struct W
{
  W &operator= (const W &) = default;
  W &operator= (W &) = default;
};
A16 two { W m; bool f; };
CHECK (two, true);
