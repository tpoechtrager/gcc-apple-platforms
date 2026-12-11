// A dylib that links the static libstdc++ gets it with -load_hidden, so that
// its symbols do not interpose the ones of a program that loads it.
// { dg-do link }
// { dg-additional-options "-dynamiclib -static-libstdc++ -###" }

int f () { return 1; }

// A message that matches is consumed, so the test for the bogus one comes first.
// { dg-bogus "-lstdc\\+\\+" "-lstdc++" { target *-*-* } 0 }
// { dg-message "-load_hidden \[^ \n\]*libstdc\\+\\+\\.a" "hidden" { target *-*-* } 0 }
// { dg-excess-errors "" }
