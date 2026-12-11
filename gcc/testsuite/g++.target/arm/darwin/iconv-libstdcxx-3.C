// Without the libstdc++ there is no reason to link libiconv.
// { dg-do link }
// { dg-additional-options "-static-libstdc++ -nostdlib++ -###" }

int main () { return 0; }

// { dg-bogus "-liconv" "iconv" { target *-*-* } 0 }
// { dg-excess-errors "" }
