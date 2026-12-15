/* Declarations that both sides of the mixed C++ tests share. The callee defines
   the functions that are not inline, the caller uses them. */
#ifdef __ARM_NEON__
#ifdef __ARM_NEON__
#include <arm_neon.h>
#endif
#endif
#ifndef __ARM_NEON__
typedef int int32x4_t __attribute__ ((vector_size (16)));
#endif
#include <stdarg.h>
#include <stddef.h>
#include <typeinfo>
#include <new>
extern "C" void abort (void);
extern "C" int printf (const char *, ...);
#define CHECK(X) do { if (!(X)) { printf ("line %d: %s\n", __LINE__, #X); abort (); } } while (0)

extern int log_n, log_v[];
void log (int);

/* Constructors, destructors, virtual and multiple inheritance, thunks,
   covariant returns. */
struct A
{
  int a; char ac;
  A (); A (int); A (const A &); virtual ~A ();
  virtual int fa (int); virtual A *self (); virtual const char *name () const;
};
struct B
{
  int b;
  B (); virtual ~B ();
  virtual int fb (int); virtual B *selfb ();
  virtual struct Big big (int);
};
struct Big { int v[5]; };
struct C : A, B
{
  int c;
  C (); C (int); ~C ();
  int fa (int); int fb (int); C *self (); C *selfb (); Big big (int);
  virtual int fc ();
  const char *name () const;
};
struct V { int v; long long vl; V (); V (int); virtual ~V (); virtual int fv (); virtual V *selfv (); };
struct VB1 : virtual V { int x1; VB1 (); ~VB1 (); int fv (); VB1 *selfv (); };
struct VB2 : virtual V { int x2; VB2 (); ~VB2 (); virtual int f2 (); };
struct VD : VB1, VB2, A { int xd; VD (); VD (int); ~VD (); int fv (); VD *selfv (); int f2 (); int fa (int); };
struct Inl : VD { int in; Inl () : in (77) {} virtual int fi () { return in; } int fv () { return 777; } };
/* Abstract, the key function is fz in the callee. */
struct Z { virtual int fz (); virtual int pure () = 0; virtual ~Z () {} };
A *new_a (int); B *new_c_as_b (); V *new_vd_as_v (); VB2 *new_vd_as_vb2 (); A *new_vd_as_a (); V *new_inl_as_v ();
void del_a (A *); void del_b (B *); void del_v (V *); int zcall (Z *);
int call_fv (V *); V *call_selfv (V *); int call_fa (A *, int); A *call_self (A *); B *call_selfb (B *); int call_fb (B *, int);
int call_big (B *);
/* Static type of the caller's own class in the callee. */
struct Z2 : Z { int z2; int pure () { return z2; } };

/* Arrays with cookies. */
struct E1 { char c; E1 (); ~E1 (); };
struct E12 { int x[3]; E12 (); ~E12 (); };
struct ED { double d; ED (); ~ED (); };
struct EN { int32x4_t n; EN (); ~EN (); };
struct ES { int x; void operator delete[] (void *, size_t); void *operator new[] (size_t); };
extern int live; extern size_t last_del;
E1 *new_e1 (int); E12 *new_e12 (int); ED *new_ed (int); EN *new_en (int); ES *new_es (int); E12 (*new_e12x (int))[2];
void del_e1 (E1 *); void del_e12 (E12 *); void del_ed (ED *); void del_en (EN *); void del_es (ES *); void del_e12x (E12 (*)[2]);

/* Member pointers. */
typedef int (C::*PMC) (); typedef int (A::*PMA) (int); typedef int (B::*PMB) (int); typedef int C::*PDC;
typedef int (VD::*PMVD) (); 
struct Plain { int p; int pf (int) const; int pg (int); };
PMA pma (); PMC pmc (int); PMB pmb (); PDC pdc (int); typedef int (C::*PMCI) (int); PMCI pmci (int);
int call_pmc (C *, PMC); int call_pmci (C *, PMCI); int get_pdc (C *, PDC); bool null_pmc (PMC); bool null_pdc (PDC); bool eq_pmci (PMCI, PMCI);
struct HasPM { char c; PMCI p; PDC d; char e; }; HasPM haspm (HasPM);

/* Guards and things that both sides define and the linker coalesces. */
int next_count ();
inline int &inl_static () { static int s = next_count (); return s; }
template <class T> struct Tm { static int sd; static T *ptr () { static T t = T (next_count ()); return &t; } };
template <class T> int Tm<T>::sd = next_count ();
int callee_inl (); int callee_tm (); int *callee_sd ();
inline int coalesced (int x) { return x * 3 + 1; }
typedef int (*intfn) (int); intfn callee_coalesced ();
struct GA { int g; GA () : g (next_count ()) {} ~GA () {} }; inline GA &ga () { static GA g; return g; } GA *callee_ga ();

/* RTTI. */
struct Local1 { virtual ~Local1 () {} int l; }; struct Local2 : Local1 { int m; };
Local1 *callee_local2 (); const std::type_info &ti_local2 (); C *to_c (A *); VD *v_to_vd (V *); void *most (V *); A *cross (VB2 *);
const std::type_info &tid (const A &);

/* Values. */
struct Empty {}; struct Empty2 : Empty {}; struct EB : Empty { int x; }; struct IB { int x; }; struct ID : IB {}; struct ID2 : IB { Empty e; }; struct CB { char c; }; struct CD : CB { char d; };
struct NT { int x; NT (int); NT (const NT &); ~NT (); }; struct TD { int x; TD (int y) : x (y) {} }; struct MV { int x; MV (MV &&); MV (int); };
struct PV { private: char p; public: char q; PV (char a, char b) : p (a), q (b) {} int sum () const { return p * 16 + q; } };
struct FS : IB { float f; }; struct EE : Empty { Empty2 e; char c; };
enum class EC : char { x = 5, y = -5 }; enum class EL : long long { big = 0x123456789all }; struct SEC { EC e; }; struct SEC2 { EC a, b; }; enum EU { eu = 5 }; struct SEU { EU e; };
struct BF { int a : 5; bool b : 1; EC c : 8; };
int v_empty (int, Empty, int); int v_empty2 (Empty2, Empty, int); Empty r_empty (); EB r_eb (int); IB r_ib (int); ID r_id (int); ID2 r_id2 (int); CB r_cb (int); CD r_cd (int); NT r_nt (int); int v_nt (int, NT, int); TD r_td (int); int v_td (TD, int);
MV r_mv (int); int v_mv (int, MV); PV r_pv (int); int v_pv (int, PV); FS r_fs (int); EE r_ee (int); EC r_ec (int); int v_ec (EC, EL, EC); EL r_el (); SEC r_sec (int); SEC2 r_sec2 (int); SEU r_seu (int); BF r_bf (int);
bool r_bool (int); int v_bool (bool, char, signed char, short); wchar_t r_wc (int); char16_t r_c16 (int); decltype (nullptr) r_null (); int &r_ref (int *); int v_rref (int &&);
ptrdiff_t r_pd (int *, int *, size_t);

/* Mangling. */
#ifdef __ARM_NEON__
int m_neon (int8x8_t, uint32x4_t, float32x2_t, poly8x8_t, poly16x8_t, float32x4x2_t);
#endif
int m_types (size_t, ptrdiff_t, wchar_t, long double, __fp16 *, signed char, va_list, long, unsigned long long);
