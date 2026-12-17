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

/* { dg-final { scan-assembler {v16@\?0@\?<v@\?>8} } } */
/* { dg-final { scan-assembler {@\?<v@\?>8@\?0} } } */
/* { dg-final { scan-assembler {D16@\?0D8} } } */
/* { dg-final { scan-assembler {\{S=ic\}24@\?0\^\{S=ic\}8\{S=ic\}16} } } */
/* { dg-final { scan-assembler {v16@\?0\{H=@\?\}8} } } */
