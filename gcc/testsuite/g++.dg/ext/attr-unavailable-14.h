#pragma GCC system_header

__attribute__ ((unavailable)) void old_function ();
struct __attribute__ ((unavailable)) old_type {};

struct holder
{
  __attribute__ ((unavailable)) void member ();
  __attribute__ ((unavailable)) static int data;
};

inline void
use_in_header (holder h)
{
  old_function ();
  h.member ();
  holder::data = 0;
  old_type *p = 0;
}

template <class T>
void
use_in_template (T h)
{
  old_function ();
  h.member ();
}

#define CALL_OLD_FUNCTION() old_function ()
