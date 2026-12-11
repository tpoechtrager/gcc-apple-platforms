// The driver adds no libstdc++ for -nostdlib++, so nothing is hidden.
// { dg-do link }
// { dg-additional-options "-dynamiclib -static-libstdc++ -nostdlib++ -###" }

int f () { return 1; }

// { dg-bogus "-load_hidden|libstdc\\+\\+\\.a|-lstdc\\+\\+" "libstdc++" { target *-*-* } 0 }
// { dg-excess-errors "" }
