/* Exceptions between the two sides. */
#include <exception>
#include <new>
#include <typeinfo>
extern "C" void abort (void);
extern "C" int printf (const char *, ...);
#define CHECK(X) do { if (!(X)) { printf ("line %d: %s\n", __LINE__, #X); abort (); } } while (0)
extern int live; struct D { int id; D (int); D (const D &); ~D (); };
struct E1 { int x; virtual ~E1 () {} }; struct E2 : E1 { int y; }; struct M1 { virtual ~M1 () {} int m; }; struct E3 : M1, E2 { int z; };
struct Big { char b[200]; double d; D dd; Big () : dd (1) {} };
void thr (int kind); /* 0 none 1 int 2 const char* 3 E2 4 E3 5 Big 6 E1* 7 std::bad_alloc 8 nullptr 9 D */
int catcher (void (*f) (int), int kind);
void pass (void (*f) (int), int kind); /* cleanups only */
int rethrow (void (*f) (int), int kind);
int nested (int);
struct Ctor { D a; D b; Ctor (int); }; struct Member { D a; Ctor c; Member (int n) : a (1), c (n) {} };
int func_try (int);
void arr (int n);
extern int arr_count; struct AE { AE (); ~AE (); int x; };
void noex (void (*f) (int), int) noexcept;
double fpregs (void (*f) (int), int kind, double a, double b, int i, int j, int k, int l);
int dyn (void (*f) (int), int n);
int lambda (void (*f) (int), int);
int uncaught ();
int statics (int);
extern "C" void c_cleanup (void (*f) (int), int, int *);
int deep (void (*f) (int), int kind, int n);
