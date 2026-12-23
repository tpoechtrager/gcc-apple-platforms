// The implicit copy and move functions of a packed class bind references to
// its packed members.  Clang does not warn about them.
// { dg-do compile { target { *-*-darwin* && c++11 } } }

struct N
{
  N ();
  N (const N &);
  N (N &&);
  N &operator= (const N &);
  N &operator= (N &&);
  int i;
};

struct __attribute__ ((packed)) P
{
  char c;
  N n;
  N a[2];
};

struct __attribute__ ((packed)) Q
{
  Q () = default;
  Q (const Q &) = default;
  Q (Q &&) = default;
  Q &operator= (const Q &) = default;
  Q &operator= (Q &&) = default;
  char c;
  N n;
};

template <class T>
void
copy (T &a, T &b)
{
  T c (a);
  T d (static_cast<T &&> (a));
  b = a;
  b = static_cast<T &&> (a);
}

template void copy (P &, P &);
template void copy (Q &, Q &);

N *
address (P &p)
{
  return &p.n;		// { dg-warning "address of packed member" }
}

void g (const N &);

void
reference (P &p)
{
  g (p.n);		// { dg-warning "address of packed member" }
}
