/* The other object of emu-tls-2.c.  */

__thread int ext_i = 21;
__thread long ext_arr[4] = { 5, 6, 7, 8 };
extern __thread int own;

int
get_ext (void)
{
  return ext_i;
}

void
set_ext (int v)
{
  ext_i = v;
}

long *
ext_arr_addr (void)
{
  return ext_arr;
}

int
get_own (void)
{
  return own;
}
