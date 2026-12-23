// A class with an inline first virtual function and an undefined second
// one does not have to be linked unless it is used.
// { dg-do link { target { aarch64*-*-darwin* armv7k-*-darwin* } } }

struct S
{
  virtual void first ();
  virtual void second ();
};
inline void S::first () { }

int main () { }
