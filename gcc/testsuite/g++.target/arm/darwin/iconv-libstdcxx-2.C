// A dylib that links the static libstdc++ hidden needs -liconv as well.
// { dg-do link }
// { dg-additional-options "-dynamiclib -static-libstdc++ -###" }

int f () { return 1; }

// { dg-message "-liconv " "iconv" { target *-*-* } 0 }
// { dg-excess-errors "" }
