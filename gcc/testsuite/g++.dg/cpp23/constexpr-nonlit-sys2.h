#pragma GCC system_header

constexpr int
sys_nonconstexpr_static (int i)
{
  static int a[] = { 1, 2 };
  return a[i];
}
