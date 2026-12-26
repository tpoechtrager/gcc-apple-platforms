/* { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } } */
/* { dg-options "-mabi=lp64" } */
/* { dg-error "arm64_32 requires '-mabi=ilp32'" "" { target *-*-* } 0 } */
