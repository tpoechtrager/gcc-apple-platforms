// -mno-hidden-static-libstdc++ keeps the static libstdc++ of a dylib as it
// was before the hiding.
// { dg-do link }
// { dg-additional-options "-dynamiclib -static-libstdc++ -mno-hidden-static-libstdc++ -###" }

int f () { return 1; }

// A message that matches is consumed, so the test for the bogus one comes first.
// { dg-bogus "-load_hidden" "hidden" { target *-*-* } 0 }
// { dg-message "libstdc\\+\\+\\.a" "static" { target *-*-* } 0 }
// { dg-excess-errors "" }
