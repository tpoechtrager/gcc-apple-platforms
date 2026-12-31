#pragma GCC system_header

template <class T>
struct __attribute__((__no_specializations__)) A {};
template <class T> struct A<T *> {};
template <> struct A<char> {};

template <class T>
__attribute__((__no_specializations__)) constexpr bool v = false;
template <class T> constexpr bool v<T *> = true;
template <> constexpr bool v<char> = true;

template <class T>
__attribute__((__no_specializations__)) void f (T) {}
template <> void f<char> (char) {}

#define SPEC(T) template <> struct A<T> {}
#define SPECV(T) template <> constexpr bool v<T> = true
#define BODY { int i; }

SPEC (short);
