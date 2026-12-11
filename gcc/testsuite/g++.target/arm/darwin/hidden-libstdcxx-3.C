// A program gets the static libstdc++ as before, not hidden.
// { dg-do link }
// { dg-additional-options "-static-libstdc++ -###" }

int main () { return 0; }

// A message that matches is consumed, so the test for the bogus one comes first.
// { dg-bogus "-load_hidden" "hidden" { target *-*-* } 0 }
// { dg-message "libstdc\\+\\+\\.a" "static" { target *-*-* } 0 }
// { dg-excess-errors "" }
