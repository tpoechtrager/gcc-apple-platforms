// The call of a noexcept block is noexcept, as in Clang.
// { dg-do compile { target c++11 } }

void
f ()
{
  void (^nb) () noexcept = ^() noexcept { };
  void (^b) () = ^{ };
  int (^ni) (int) noexcept = ^(int x) noexcept { return x; };
  static_assert (noexcept (nb ()), "");
  static_assert (!noexcept (b ()), "");
  static_assert (noexcept (ni (1)), "");
}
