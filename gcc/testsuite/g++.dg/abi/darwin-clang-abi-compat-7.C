// Test that other versions of -fclang-abi-compat are rejected.
// { dg-do compile { target *-*-darwin* } }
// { dg-options "-fclang-abi-compat=5" }
// { dg-error "unrecognized argument in option .-fclang-abi-compat=5." "" { target *-*-* } 0 }
// { dg-prune-output "valid arguments" }
int i;
