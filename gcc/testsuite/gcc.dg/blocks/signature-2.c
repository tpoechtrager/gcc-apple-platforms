/* The signature of a block for many types is the same as Clang's
   (the expected strings come from Clang 23).  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */
/* { dg-require-effective-target lp64 } */

#include <stdio.h>
#include <string.h>
#include <stddef.h>

/* On Darwin, a block pointer in a signature carries its own signature, as
   with Clang.  */
#ifdef __APPLE__
# define BLOCK_VOID "@?<v@?>"
#else
# define BLOCK_VOID "@?"
#endif

struct S1 { int a; char b; };
struct S2 { long a[3]; double d; };
struct S3 { struct S1 in; short *p; };
struct E { };
struct BF { int a:3; unsigned b:5; };
union U { int i; char c; double d; };
struct SS;
enum En { A, B };
typedef void (^blk)(void);
typedef int (*fp)(int);

struct S4 { char c; double d; };
struct S5 { struct S1 a[2]; char name[5]; };
union U2 { struct S1 s; long l[2]; };
struct S6 { void (^b)(void); fp f; const char *s; };
struct S7 { _Bool x; unsigned char y; unsigned short z; };
struct S8 { struct S1 *p; struct S8 *self; struct SS *q; int (*f)(int); };
typedef struct { int a; char b; } TA;
typedef struct TB { int a; } TB;
typedef union { int a; } TU;
struct S9 { int a:3; int :4; char b; long long c:40; };
struct S10 { struct { int x; } in; union { int y; char z; }; };
struct S11 { struct S8 s; struct S8 *ps; };
struct S12 { char c; };
struct S13 { char c[3]; };
struct BL { void *isa; int flags; int reserved; void *invoke; unsigned long *desc; };
static const char *
sig (void *b)
{
 struct BL *l = (struct BL *) b;
 if (!(l->flags & (1 << 30)))
    return "(none)";
 unsigned long *d = l->desc + 2;
 if (l->flags & (1 << 25))
    d += 2;
 return *(const char **) d;
}

typedef char T0;
T0 (^r0)(void) = ^T0(void) { return *(T0*)0; };
void (^m0)(int, T0, char) = ^(int p, T0 x, char q) { };
typedef unsigned char T2;
T2 (^r2)(void) = ^T2(void) { return *(T2*)0; };
void (^m2)(int, T2, char) = ^(int p, T2 x, char q) { };
typedef int T5;
T5 (^r5)(void) = ^T5(void) { return *(T5*)0; };
void (^m5)(int, T5, char) = ^(int p, T5 x, char q) { };
typedef long T7;
T7 (^r7)(void) = ^T7(void) { return *(T7*)0; };
void (^m7)(int, T7, char) = ^(int p, T7 x, char q) { };
typedef float T11;
T11 (^r11)(void) = ^T11(void) { return *(T11*)0; };
void (^m11)(int, T11, char) = ^(int p, T11 x, char q) { };
typedef double T12;
T12 (^r12)(void) = ^T12(void) { return *(T12*)0; };
void (^m12)(int, T12, char) = ^(int p, T12 x, char q) { };
typedef int * T15;
T15 (^r15)(void) = ^T15(void) { return *(T15*)0; };
void (^m15)(int, T15, char) = ^(int p, T15 x, char q) { };
typedef char * T17;
T17 (^r17)(void) = ^T17(void) { return *(T17*)0; };
void (^m17)(int, T17, char) = ^(int p, T17 x, char q) { };
typedef unsigned char * T19;
T19 (^r19)(void) = ^T19(void) { return *(T19*)0; };
void (^m19)(int, T19, char) = ^(int p, T19 x, char q) { };
typedef struct S1 T23;
T23 (^r23)(void) = ^T23(void) { return *(T23*)0; };
void (^m23)(int, T23, char) = ^(int p, T23 x, char q) { };
typedef struct S2 T24;
T24 (^r24)(void) = ^T24(void) { return *(T24*)0; };
void (^m24)(int, T24, char) = ^(int p, T24 x, char q) { };
typedef struct S3 T25;
T25 (^r25)(void) = ^T25(void) { return *(T25*)0; };
void (^m25)(int, T25, char) = ^(int p, T25 x, char q) { };
typedef struct E T26;
T26 (^r26)(void) = ^T26(void) { return *(T26*)0; };
void (^m26)(int, T26, char) = ^(int p, T26 x, char q) { };
typedef struct BF T27;
T27 (^r27)(void) = ^T27(void) { return *(T27*)0; };
void (^m27)(int, T27, char) = ^(int p, T27 x, char q) { };
typedef union U T28;
T28 (^r28)(void) = ^T28(void) { return *(T28*)0; };
void (^m28)(int, T28, char) = ^(int p, T28 x, char q) { };
typedef struct SS * T30;
T30 (^r30)(void) = ^T30(void) { return *(T30*)0; };
void (^m30)(int, T30, char) = ^(int p, T30 x, char q) { };
typedef enum En T31;
T31 (^r31)(void) = ^T31(void) { return *(T31*)0; };
void (^m31)(int, T31, char) = ^(int p, T31 x, char q) { };
typedef blk T32;
T32 (^r32)(void) = ^T32(void) { return *(T32*)0; };
void (^m32)(int, T32, char) = ^(int p, T32 x, char q) { };
typedef fp T33;
T33 (^r33)(void) = ^T33(void) { return *(T33*)0; };
void (^m33)(int, T33, char) = ^(int p, T33 x, char q) { };
typedef int (*T34)[3];
T34 (^r34)(void) = ^T34(void) { return *(T34*)0; };
void (^m34)(int, T34, char) = ^(int p, T34 x, char q) { };
typedef _Complex double T38;
T38 (^r38)(void) = ^T38(void) { return *(T38*)0; };
void (^m38)(int, T38, char) = ^(int p, T38 x, char q) { };
typedef struct S4 T41;
T41 (^r41)(void) = ^T41(void) { return *(T41*)0; };
void (^m41)(int, T41, char) = ^(int p, T41 x, char q) { };
typedef struct S5 T42;
T42 (^r42)(void) = ^T42(void) { return *(T42*)0; };
void (^m42)(int, T42, char) = ^(int p, T42 x, char q) { };
typedef union U2 T43;
T43 (^r43)(void) = ^T43(void) { return *(T43*)0; };
void (^m43)(int, T43, char) = ^(int p, T43 x, char q) { };
typedef struct S6 T44;
T44 (^r44)(void) = ^T44(void) { return *(T44*)0; };
void (^m44)(int, T44, char) = ^(int p, T44 x, char q) { };
typedef struct S8 T50;
T50 (^r50)(void) = ^T50(void) { return *(T50*)0; };
void (^m50)(int, T50, char) = ^(int p, T50 x, char q) { };
typedef struct S8 * T51;
T51 (^r51)(void) = ^T51(void) { return *(T51*)0; };
void (^m51)(int, T51, char) = ^(int p, T51 x, char q) { };
typedef TA T52;
T52 (^r52)(void) = ^T52(void) { return *(T52*)0; };
void (^m52)(int, T52, char) = ^(int p, T52 x, char q) { };
typedef struct S9 T56;
T56 (^r56)(void) = ^T56(void) { return *(T56*)0; };
void (^m56)(int, T56, char) = ^(int p, T56 x, char q) { };
typedef struct S10 T57;
T57 (^r57)(void) = ^T57(void) { return *(T57*)0; };
void (^m57)(int, T57, char) = ^(int p, T57 x, char q) { };
typedef struct S11 T58;
T58 (^r58)(void) = ^T58(void) { return *(T58*)0; };
void (^m58)(int, T58, char) = ^(int p, T58 x, char q) { };
typedef struct S12 T60;
T60 (^r60)(void) = ^T60(void) { return *(T60*)0; };
void (^m60)(int, T60, char) = ^(int p, T60 x, char q) { };
typedef struct S13 T61;
T61 (^r61)(void) = ^T61(void) { return *(T61*)0; };
void (^m61)(int, T61, char) = ^(int p, T61 x, char q) { };
typedef struct S1 ** T63;
T63 (^r63)(void) = ^T63(void) { return *(T63*)0; };
void (^m63)(int, T63, char) = ^(int p, T63 x, char q) { };
typedef enum En * T64;
T64 (^r64)(void) = ^T64(void) { return *(T64*)0; };
void (^m64)(int, T64, char) = ^(int p, T64 x, char q) { };
typedef blk * T67;
T67 (^r67)(void) = ^T67(void) { return *(T67*)0; };
void (^m67)(int, T67, char) = ^(int p, T67 x, char q) { };
typedef const struct S1 * T69;
T69 (^r69)(void) = ^T69(void) { return *(T69*)0; };
void (^m69)(int, T69, char) = ^(int p, T69 x, char q) { };
typedef struct S1 * const T70;
void (^m70)(int, T70, char) = ^(int p, T70 x, char q) { };
static int bad;
static void
check (const char *n, void *b, const char *want)
{
 const char *got = sig (b);
 if (strcmp (got, want))
    {
      printf ("%s: got %s want %s\n", n, got, want);
      bad = 1;
    }
}

int
main (void)
{
  check ("m0", (void *) m0, "v20@?0i8c12c16");
  check ("r0", (void *) r0, "c8@?0");
  check ("m2", (void *) m2, "v20@?0i8C12c16");
  check ("r2", (void *) r2, "C8@?0");
  check ("m5", (void *) m5, "v20@?0i8i12c16");
  check ("r5", (void *) r5, "i8@?0");
  check ("m7", (void *) m7, "v24@?0i8q12c20");
  check ("r7", (void *) r7, "q8@?0");
  check ("m11", (void *) m11, "v20@?0i8f12c16");
  check ("r11", (void *) r11, "f8@?0");
  check ("m12", (void *) m12, "v24@?0i8d12c20");
  check ("r12", (void *) r12, "d8@?0");
  check ("m15", (void *) m15, "v24@?0i8^i12c20");
  check ("r15", (void *) r15, "^i8@?0");
  check ("m17", (void *) m17, "v24@?0i8*12c20");
  check ("r17", (void *) r17, "*8@?0");
  check ("m19", (void *) m19, "v24@?0i8*12c20");
  check ("r19", (void *) r19, "*8@?0");
  check ("m23", (void *) m23, "v24@?0i8{S1=ic}12c20");
  check ("r23", (void *) r23, "{S1=ic}8@?0");
  check ("m24", (void *) m24, "v48@?0i8{S2=[3q]d}12c44");
  check ("r24", (void *) r24, "{S2=[3q]d}8@?0");
  check ("m25", (void *) m25, "v32@?0i8{S3={S1=ic}^s}12c28");
  check ("r25", (void *) r25, "{S3={S1=ic}^s}8@?0");
  check ("m26", (void *) m26, "v16@?0i8{E=}12c12");
  check ("r26", (void *) r26, "{E=}8@?0");
  check ("m27", (void *) m27, "v20@?0i8{BF=b3b5}12c16");
  check ("r27", (void *) r27, "{BF=b3b5}8@?0");
  check ("m28", (void *) m28, "v24@?0i8(U=icd)12c20");
  check ("r28", (void *) r28, "(U=icd)8@?0");
  check ("m30", (void *) m30, "v24@?0i8^{SS=}12c20");
  check ("r30", (void *) r30, "^{SS=}8@?0");
  check ("m31", (void *) m31, "v20@?0i8i12c16");
  check ("r31", (void *) r31, "i8@?0");
  check ("m32", (void *) m32, "v24@?0i8" BLOCK_VOID "12c20");
  check ("r32", (void *) r32, BLOCK_VOID "8@?0");
  check ("m33", (void *) m33, "v24@?0i8^?12c20");
  check ("r33", (void *) r33, "^?8@?0");
  check ("m34", (void *) m34, "v24@?0i8^[3i]12c20");
  check ("r34", (void *) r34, "^[3i]8@?0");
  check ("m38", (void *) m38, "v32@?0i8jd12c28");
  check ("r38", (void *) r38, "jd8@?0");
  check ("m41", (void *) m41, "v32@?0i8{S4=cd}12c28");
  check ("r41", (void *) r41, "{S4=cd}8@?0");
  check ("m42", (void *) m42, "v40@?0i8{S5=[2{S1=ic}][5c]}12c36");
  check ("r42", (void *) r42, "{S5=[2{S1=ic}][5c]}8@?0");
  check ("m43", (void *) m43, "v32@?0i8(U2={S1=ic}[2q])12c28");
  check ("r43", (void *) r43, "(U2={S1=ic}[2q])8@?0");
  check ("m44", (void *) m44, "v40@?0i8{S6=@?^?*}12c36");
  check ("r44", (void *) r44, "{S6=@?^?*}8@?0");
  check ("m50", (void *) m50, "v48@?0i8{S8=^{S1}^{S8}^{SS}^?}12c44");
  check ("r50", (void *) r50, "{S8=^{S1}^{S8}^{SS}^?}8@?0");
  check ("m51", (void *) m51, "v24@?0i8^{S8=^{S1}^{S8}^{SS}^?}12c20");
  check ("r51", (void *) r51, "^{S8=^{S1}^{S8}^{SS}^?}8@?0");
  check ("m52", (void *) m52, "v24@?0i8{?=ic}12c20");
  check ("r52", (void *) r52, "{?=ic}8@?0");
  check ("m56", (void *) m56, "v24@?0i8{S9=b3b4cb40}12c20");
  check ("r56", (void *) r56, "{S9=b3b4cb40}8@?0");
  check ("m57", (void *) m57, "v24@?0i8{S10={?=i}(?=ic)}12c20");
  check ("r57", (void *) r57, "{S10={?=i}(?=ic)}8@?0");
  check ("m58", (void *) m58, "v56@?0i8{S11={S8=^{S1}^{S8}^{SS}^?}^{S8}}12c52");
  check ("r58", (void *) r58, "{S11={S8=^{S1}^{S8}^{SS}^?}^{S8}}8@?0");
  check ("m60", (void *) m60, "v17@?0i8{S12=c}12c13");
  check ("r60", (void *) r60, "{S12=c}8@?0");
  check ("m61", (void *) m61, "v19@?0i8{S13=[3c]}12c15");
  check ("r61", (void *) r61, "{S13=[3c]}8@?0");
  check ("m63", (void *) m63, "v24@?0i8^^{S1}12c20");
  check ("r63", (void *) r63, "^^{S1}8@?0");
  check ("m64", (void *) m64, "v24@?0i8^i12c20");
  check ("r64", (void *) r64, "^i8@?0");
  check ("m67", (void *) m67, "v24@?0i8^@?12c20");
  check ("r67", (void *) r67, "^@?8@?0");
  check ("m69", (void *) m69, "v24@?0i8^{S1=ic}12c20");
  check ("r69", (void *) r69, "^{S1=ic}8@?0");
  check ("m70", (void *) m70, "v24@?0i8r^{S1=ic}12c20");
  return bad;
}
