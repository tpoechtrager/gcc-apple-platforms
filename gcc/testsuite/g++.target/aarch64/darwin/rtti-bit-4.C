/* The most significant bit of the name pointer must not be visible, and typeinfo
   with and without it must compare by name.  */
/* { dg-do run { target lp64 } } */
/* { dg-options "-O2 -std=c++17" } */

#include <typeinfo>
#include <typeindex>
#include <any>

struct A { virtual ~A () {} };
struct B : A { int i = 1; };
struct C : A { };
struct K { virtual void f (); };
void K::f () {}
typedef unsigned long word;

/* A copy of the typeinfo of T, as another linked image has it.  */
template <class T>
const std::type_info &
other (bool mark)
{
  static word copy[4];
  __builtin_memcpy (copy, &typeid (T), sizeof (std::type_info));
  static char name[32];
  __builtin_strcpy (name, typeid (T).name ());
  copy[1] = (word) name | (word) mark << 63;
  return reinterpret_cast<std::type_info &> (copy);
}

template <class T>
void
check ()
{
  for (int mark = 0; mark < 2; mark++)
    {
      const std::type_info &o = other<T> (mark), &t = typeid (T);
      if (!(o == t) || !(t == o) || o == typeid (C) || typeid (C) == o)
	__builtin_abort ();
      if (o.before (t) || t.before (o))
	__builtin_abort ();
      if (o.before (typeid (C)) != t.before (typeid (C))
	  || typeid (C).before (o) != typeid (C).before (t))
	__builtin_abort ();
      if (o.hash_code () != t.hash_code ()
	  || std::type_index (o) != std::type_index (t))
	__builtin_abort ();
      if ((word) o.name () >> 56 || (word) t.name () >> 56)
	__builtin_abort ();
    }
}

int
main ()
{
  check<A> ();
  check<B> ();
  check<K> ();
  check<int **> ();
  check<word> ();
  if (__builtin_strcmp (typeid (A).name (), "1A"))
    __builtin_abort ();

  A *p = new B;
  asm ("" : "+r" (p));
  if (typeid (*p) != typeid (B) || !dynamic_cast<B *> (p)
      || dynamic_cast<C *> (p))
    __builtin_abort ();
  std::any a = 1;
  if (a.type () != typeid (int) || std::any_cast<int> (a) != 1)
    __builtin_abort ();
  try { throw B (); }
  catch (C &) { __builtin_abort (); }
  catch (A &r) { if (static_cast<B &> (r).i != 1) __builtin_abort (); }
}
