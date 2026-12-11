// The same for a bundle, and for -static-libgcc, which also selects the static
// libstdc++ on Darwin.
// { dg-do link }
// { dg-additional-options "-bundle -static-libgcc -###" }

int f () { return 1; }

// A message that matches is consumed, so the test for the bogus one comes first.
// { dg-bogus "-lstdc\\+\\+" "-lstdc++" { target *-*-* } 0 }
// { dg-message "-load_hidden \[^ \n\]*libstdc\\+\\+\\.a" "hidden" { target *-*-* } 0 }
// { dg-excess-errors "" }
