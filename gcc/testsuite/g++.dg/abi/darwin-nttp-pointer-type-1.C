// Pointers of different types to the same object are different arguments
// of a placeholder non-type template parameter.
// { dg-do compile { target { *-*-darwin* && c++20 } } }

extern int scalar;
extern int array[4];
extern int grid[2][3];

template <auto V> struct T { };

static_assert (!__is_same (T<&scalar>, T<static_cast<const int *> (&scalar)>));
static_assert (!__is_same (T<&scalar>, T<static_cast<void *> (&scalar)>));
static_assert (!__is_same (T<&array>, T<array>));
static_assert (!__is_same (T<&grid[1]>, T<grid[1]>));

template <const int *P> struct C { };
static_assert (__is_same (C<&scalar>, C<static_cast<const int *> (&scalar)>));
