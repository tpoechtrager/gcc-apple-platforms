#include "thread_local-extern-init2.h"

struct Dtor { Dtor () : v (42) {} int v; };
template thread_local Dtor X<char>::m;

int
get (void *p)
{
  return static_cast<Dtor *> (p)->v;
}
