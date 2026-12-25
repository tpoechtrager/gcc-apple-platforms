/* The signature of a block on Darwin is spelled as Clang does it: the block
   type of a parameter or result with its own signature, long double as D.  */
/* { dg-do compile } */

struct S { int a; char b; };
typedef void (^vb) (void);

void (^f1) (vb) = ^(vb b) { };
vb (^f2) (void) = ^vb (void) { return 0; };
long double (^f3) (long double) = ^long double (long double d) { return d; };
struct S (^f4) (struct S *, struct S) = ^struct S (struct S *p, struct S s) { return s; };
struct H { vb in; };
void (^f5) (struct H) = ^(struct H x) { };

/* { dg-final { scan-assembler {v16@\?0@\?<v@\?>8} { target lp64 } } } */
/* { dg-final { scan-assembler {@\?<v@\?>8@\?0} { target lp64 } } } */
/* { dg-final { scan-assembler {D16@\?0D8} { target lp64 } } } */
/* { dg-final { scan-assembler {\{S=ic\}24@\?0\^\{S=ic\}8\{S=ic\}16} { target lp64 } } } */
/* { dg-final { scan-assembler {v16@\?0\{H=@\?\}8} { target lp64 } } } */
/* arm64_32: pointers have 4 bytes.  */
/* { dg-final { scan-assembler {v8@\?0@\?<v@\?>4} { target ilp32 } } } */
/* { dg-final { scan-assembler {@\?<v@\?>4@\?0} { target ilp32 } } } */
/* { dg-final { scan-assembler {D12@\?0D4} { target ilp32 } } } */
/* { dg-final { scan-assembler {\{S=ic\}16@\?0\^\{S=ic\}4\{S=ic\}8} { target ilp32 } } } */
/* { dg-final { scan-assembler {v8@\?0\{H=@\?\}4} { target ilp32 } } } */
