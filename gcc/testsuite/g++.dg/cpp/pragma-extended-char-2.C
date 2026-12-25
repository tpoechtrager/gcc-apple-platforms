// The error stays for normal code and for pragmas that are evaluated.
// { dg-do compile }

int a′b; // { dg-error "extended character . is not valid in an identifier" }
#pragma GCC diagnostic ignored_x′ // { dg-error "not valid in an identifier" }
// { dg-warning "expected" "" { target *-*-* } .-1 }
