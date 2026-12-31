// PR c++/36797

template <int> struct A { };

template <class T>
int foo (A<__is_empty (T)>* = 0); // mangled as in Clang

int main ()
{
    foo<int>();
}
