// If we can see the definition at the use site, we don't need to bother
// with a wrapper.  Where the ABI has a wrapper for every variable with
// external linkage, the wrapper exists for other translation units.

// { dg-do compile { target c++11 } }
// { dg-require-effective-target tls }
// { dg-final { scan-assembler-not "_ZTW1i" { target { ! cxx_tls_wrapper_abi } } } }
// { dg-final { scan-assembler "_ZTW1i" { target cxx_tls_wrapper_abi } } }
// { dg-final { scan-assembler-not "(bl|call)\t_?_ZTW1i" { target cxx_tls_wrapper_abi } } }

thread_local int i = 42;

int main()
{
  return i - 42;
}
