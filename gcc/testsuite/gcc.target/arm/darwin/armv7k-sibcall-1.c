/* Test calls in a function which returns a structure of more than 16 bytes on
   armv7k.  Such a structure is returned in memory, so a call cannot be a tail
   call unless it stores the result there.  */
/* { dg-do compile } */
/* { dg-options "-arch armv7k -O2 -w -fpermissive -std=gnu17" } */

struct s17 { char c[17]; };
struct s24 { long long a, b, c; };
struct s64 { long long a[8]; };
struct hfa { double a, b, c, d; };
struct big { int a[10]; };

extern void gv (void);
extern int gi (int);
extern struct s24 g24 (void);
extern struct s64 g64 (void);
extern void (*pv) (void);
extern struct s24 (*p24) (void);

struct s17 f17v (void) { gv (); }
struct s24 f24v (void) { gv (); }
struct s64 f64v (void) { gv (); }
struct hfa fhfa (void) { gv (); }
struct s24 f24i (void) { gi (1); }
struct s24 f24p (void) { pv (); }
struct s24 f24s (void) { g24 (); }
struct s64 f64s (void) { return g64 (); }
struct s24 f24r (void) { return g24 (); }
struct s24 f24rp (void) { return p24 (); }

/* K&R code, as gcc.target/arm/pr65647.c.  */
struct big fn1 ();
struct big fn2 () { fn1 (1, 2); fn3 (); }
