#pragma GCC system_header

template <class T>
struct __attribute__((__no_specializations__)) A {};
template <> struct A<char> {};
