// The static libstdc++ has the functions of std::format that convert from the
// encoding of a locale with iconv, which is in libiconv on Darwin and not in
// libSystem.  A program that links it needs -liconv.
// { dg-do link }
// { dg-additional-options "-static-libstdc++ -###" }

int main () { return 0; }

// { dg-message "-liconv \[^\n\]*libstdc\\+\\+\\.a" "iconv" { target *-*-* } 0 }
// { dg-excess-errors "" }
