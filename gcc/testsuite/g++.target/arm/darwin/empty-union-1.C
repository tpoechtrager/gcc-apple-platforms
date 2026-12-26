// As Clang: an empty class as a member of a union does not stop the union
// from being a homogeneous aggregate, so it is passed and returned in
// VFP registers.
// { dg-do run }
// { dg-options "-std=c++20 -O2 -w" }

struct E {};
struct D : E {};
typedef float V4 __attribute__ ((vector_size (16)));
struct H2 { float a, b; };

union Uf { E e; float m; };
union Ul { float m; E e; };
union Ua { float m; E e[2]; };
union Ub { float m; D e; };
union Un { float m; [[no_unique_address]] E e; };
union Ud { E e; double m; };
union Uh { E e; H2 m; };
union Uv { E e; V4 m; };
// A structure with such a union is a homogeneous aggregate as well.
struct S { Ul u; float x; };

// Call the functions as if the union was its member alone.
template<class U, class T> U value;

template<class U, class T>
__attribute__ ((noipa)) U
give (T)
{
  return value<U, T>;
}

template<class U, class T>
__attribute__ ((noipa)) void
take (U u, T y)
{
  if (__builtin_memcmp (&u, &value<U, T>, sizeof (T)) != 0
      || __builtin_memcmp (&y, &value<U, T>, sizeof (T)) == 0)
    __builtin_abort ();
}

template<class U, class T>
__attribute__ ((noipa)) void
check (T x, T other)
{
  __builtin_memcpy (&value<U, T>, &x, sizeof x);

  T (*volatile r) (T) = reinterpret_cast<T (*) (T)> (&give<U, T>);
  T got = r (other);
  if (__builtin_memcmp (&got, &x, sizeof x) != 0)
    __builtin_abort ();

  void (*volatile t) (T, T)
    = reinterpret_cast<void (*) (T, T)> (&take<U, T>);
  t (x, other);
}

int
main ()
{
#if !defined (__arm__) || defined (__ARM_ARCH_7K__)
  check<Uf> (1.5f, 9.0f);
  check<Ul> (1.5f, 9.0f);
  check<Ua> (1.5f, 9.0f);
  check<Ub> (1.5f, 9.0f);
  check<Un> (1.5f, 9.0f);
  check<Ud> (1.5, 9.0);
  check<Uh> (H2 { 1.5f, 2.5f }, H2 { 9.0f, 8.0f });
  check<Uv> (V4 { 1.5f, 2.5f, 3.5f, 4.5f }, V4 { 9.0f, 8.0f, 7.0f, 6.0f });
  check<S> (H2 { 1.5f, 2.5f }, H2 { 9.0f, 8.0f });
#endif
}
