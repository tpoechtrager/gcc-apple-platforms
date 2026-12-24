#pragma GCC system_header

constexpr int
sys_static (int i)
{
  static constexpr int a[] = { 1, 2, 3 };
  return a[i];
}

template <class T>
constexpr T
sys_static_template (int i)
{
  static constexpr bool b = sizeof (T) > 0;
  static constexpr T a[] = { 1, 2, 3 };
  return b ? a[i] : T ();
}

constexpr int
sys_thread_local ()
{
  static thread_local constexpr int t = 4;
  return t;
}
