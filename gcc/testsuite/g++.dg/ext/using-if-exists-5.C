// __has_attribute and __has_cpp_attribute of using_if_exists.
// { dg-do preprocess }

#if !__has_attribute (using_if_exists)
#error
#endif
#if !__has_attribute (__using_if_exists__)
#error
#endif
#if !__has_cpp_attribute (clang::using_if_exists)
#error
#endif
#if !__has_cpp_attribute (_Clang::__using_if_exists__)
#error
#endif
// A using-declaration ignores the gnu namespace.
#if __has_cpp_attribute (gnu::using_if_exists)
#error
#endif
#if __has_attribute (gnu::using_if_exists)
#error
#endif
