// Which empty classes Darwin passes, as Clang does: a function reads the
// argument that follows an ignored class from the place of the first one.
// { dg-do run { target *-*-darwin* } }
// { dg-options "-O2" }

struct Empty {};
struct Unnamed { int : 28; };
struct Member { Empty e; };

template<class T> __attribute__ ((noipa)) int
second (T, int b)
{
  return b;
}

template<class T> static bool
ignored ()
{
  int (*volatile f) (int) = reinterpret_cast<int (*) (int)> (&second<T>);
  return f (42) == 42;
}

template<class T> static bool
passed ()
{
  int (*volatile f) (int, int)
    = reinterpret_cast<int (*) (int, int)> (&second<T>);
  return f (0, 42) == 42;
}

int
main ()
{
#if defined (__arm__) && !defined (__ARM_ARCH_7K__)
  // APCS passes every class.
  if (!passed<Empty> () || !passed<Unnamed> () || !passed<Member> ())
    __builtin_abort ();
#else
  if (!ignored<Empty> () || !ignored<Unnamed> ())
    __builtin_abort ();
# ifdef __x86_64__
  if (!ignored<Member> ())
    __builtin_abort ();
# else
  // A member of class type makes a class not empty.
  if (!passed<Member> ())
    __builtin_abort ();
# endif
#endif
  return 0;
}

// { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } }
