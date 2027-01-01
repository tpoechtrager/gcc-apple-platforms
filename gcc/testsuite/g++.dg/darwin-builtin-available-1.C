// __builtin_available in C++: templates, lambdas, initializers and constant
// expressions.
// { dg-do compile { target *-*-darwin* } }
// { dg-options "-std=c++20 -mmacosx-version-min=11.0 -fdump-tree-gimple" }

template<typename T, int N>
int
t (T x)
{
  if (__builtin_available (macOS 12, *))
    return N + x;
  return __builtin_available (macOS 10.15, *) ? 2 : 3;
}

int u = t<int, 1> (1) + t<long, 2> (2);

int v = __builtin_available (macOS 13, *);

auto l = [] { return __builtin_available (macOS 14, *); };
int y = l ();

template<typename T>
concept C = requires { __builtin_available (macOS 99, *); };
static_assert (C<int>);
static_assert (noexcept (__builtin_available (macOS 99, *)));
static_assert (noexcept (__builtin_available (*)));
static_assert (__is_same (decltype (__builtin_available (*)), bool));
static_assert (__is_same (decltype (__builtin_available (macOS 99, *)), bool));

constexpr bool
c (bool b)
{
  return b ? __builtin_available (*) : false;
}
static_assert (!c (false));

constexpr bool a = __builtin_available (*); // { dg-error "call to non-.constexpr. function" }
static_assert (__builtin_available (macOS 99, *)); // { dg-error "non-constant condition|call to non-.constexpr. function" }

void
w ()
{
  if constexpr (__builtin_available (macOS 1, *)) // { dg-error "call to non-.constexpr. function" }
    ;
}

// { dg-prune-output "in .constexpr. expansion" }
// { dg-prune-output "non-constant condition" }
// { dg-final { scan-tree-dump-times "__builtin_available \\(1, 12, 0, 0\\)" 2 "gimple" } }
// { dg-final { scan-tree-dump "__builtin_available \\(1, 13, 0, 0\\)" "gimple" } }
// { dg-final { scan-tree-dump "__builtin_available \\(1, 14, 0, 0\\)" "gimple" } }
