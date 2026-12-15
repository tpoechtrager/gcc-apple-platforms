#include "cxx.h"
#include <stdlib.h>
int log_n, log_v[64];
void log (int x) { log_v[log_n++] = x; }
A::A () : a (1), ac (2) { log (1); } A::A (int x) : a (x), ac (3) { log (2); } A::A (const A &o) : a (o.a + 1) { log (3); } A::~A () { log (4); }
int A::fa (int x) { return a + x; } A *A::self () { return this; } const char *A::name () const { return "A"; }
B::B () : b (10) { log (5); } B::~B () { log (6); } int B::fb (int x) { return b + x; } B *B::selfb () { return this; } Big B::big (int x) { Big r = { { x, b } }; return r; }
C::C () : c (20) { log (7); } C::C (int x) : A (x), c (x + 1) { log (8); } C::~C () { log (9); }
int C::fa (int x) { return c * 100 + x; } int C::fb (int x) { return c * 1000 + x; } C *C::self () { return this; } C *C::selfb () { return this; } Big C::big (int x) { Big r = { { x, b, c, a, 9 } }; return r; } int C::fc () { return c; } const char *C::name () const { return "C"; }
V::V () : v (30), vl (31) { log (10); } V::V (int x) : v (x), vl (x) { log (11); } V::~V () { log (12); } int V::fv () { return v; } V *V::selfv () { return this; }
VB1::VB1 () : x1 (40) { log (13); } VB1::~VB1 () { log (14); } int VB1::fv () { return x1; } VB1 *VB1::selfv () { return this; }
VB2::VB2 () : x2 (50) { log (15); } VB2::~VB2 () { log (16); } int VB2::f2 () { return x2; }
VD::VD () : xd (60) { log (17); } VD::VD (int x) : V (x), A (x + 1), xd (x + 2) { log (18); } VD::~VD () { log (19); } int VD::fv () { return xd * 10 + v; } VD *VD::selfv () { return this; } int VD::f2 () { return xd + x2; } int VD::fa (int x) { return xd + a + x; }
int Z::fz () { return 5; } int zcall (Z *z) { return z->fz () * 100 + z->pure (); }
A *new_a (int x) { return new A (x); } B *new_c_as_b () { return new C; } V *new_vd_as_v () { return new VD; } VB2 *new_vd_as_vb2 () { return new VD (7); } A *new_vd_as_a () { return new VD (8); } V *new_inl_as_v () { return new Inl; }
void del_a (A *p) { delete p; } void del_b (B *p) { delete p; } void del_v (V *p) { delete p; }
int call_fv (V *p) { return p->fv (); } V *call_selfv (V *p) { return p->selfv (); } int call_fa (A *p, int x) { return p->fa (x); } A *call_self (A *p) { return p->self (); } B *call_selfb (B *p) { return p->selfb (); } int call_fb (B *p, int x) { return p->fb (x); }
int call_big (B *p) { Big b = p->big (3); return b.v[0] + b.v[4] * 10; }

int live; size_t last_del;
E1::E1 () { live++; } E1::~E1 () { live--; } E12::E12 () { live++; x[0] = live; } E12::~E12 () { live--; } ED::ED () { live++; } ED::~ED () { live--; } EN::EN () { live++; } EN::~EN () { live--; }
void ES::operator delete[] (void *p, size_t n) { last_del = n; free (p); } void *ES::operator new[] (size_t n) { return malloc (n); }
E1 *new_e1 (int n) { return new E1[n]; } E12 *new_e12 (int n) { return new E12[n]; } ED *new_ed (int n) { return new ED[n]; } EN *new_en (int n) { return new EN[n]; } ES *new_es (int n) { return new ES[n]; } E12 (*new_e12x (int n))[2] { return new E12[n][2]; }
void del_e1 (E1 *p) { delete[] p; } void del_e12 (E12 *p) { delete[] p; } void del_ed (ED *p) { delete[] p; } void del_en (EN *p) { delete[] p; } void del_es (ES *p) { delete[] p; } void del_e12x (E12 (*p)[2]) { delete[] p; }

PMA pma () { return &A::fa; } PMC pmc (int i) { return i ? &C::fc : 0; } PMB pmb () { return &B::fb; } PDC pdc (int i) { return i == 0 ? &C::a : i == 1 ? &C::b : i == 2 ? &C::c : (PDC) 0; }
PMCI pmci (int i) { return i == 0 ? static_cast<PMCI> (&A::fa) : i == 1 ? static_cast<PMCI> (&B::fb) : i == 2 ? &C::fb : 0; }
int Plain::pf (int x) const { return p + x; } int Plain::pg (int x) { return p - x; }
int call_pmc (C *c, PMC p) { return (c->*p) (); } int call_pmci (C *c, PMCI p) { return (c->*p) (3); } int get_pdc (C *c, PDC p) { return c->*p; } bool null_pmc (PMC p) { return !p; } bool null_pdc (PDC p) { return p == 0; } bool eq_pmci (PMCI a, PMCI b) { return a == b; }
HasPM haspm (HasPM h) { h.c++; h.e--; return h; }

static int count; int next_count () { return ++count; }
int callee_inl () { return inl_static (); } int callee_tm () { return *Tm<short>::ptr (); } int *callee_sd () { return &Tm<int>::sd; } intfn callee_coalesced () { return coalesced; } GA *callee_ga () { return &ga (); }

Local1 *callee_local2 () { return new Local2; } const std::type_info &ti_local2 () { return typeid (Local2); } C *to_c (A *p) { return dynamic_cast<C *> (p); } VD *v_to_vd (V *p) { return dynamic_cast<VD *> (p); } void *most (V *p) { return dynamic_cast<void *> (p); } A *cross (VB2 *p) { return dynamic_cast<A *> (p); }
const std::type_info &tid (const A &r) { return typeid (r); }

NT::NT (int y) : x (y) { log (70); } NT::NT (const NT &o) : x (o.x + 1) { log (71); } NT::~NT () { log (72); } MV::MV (MV &&o) : x (o.x + 1) { o.x = 0; } MV::MV (int y) : x (y) {}
int v_empty (int a, Empty, int b) { return a * 10 + b; } int v_empty2 (Empty2, Empty, int b) { return b; } Empty r_empty () { return Empty (); } EB r_eb (int x) { EB e; e.x = x; return e; } IB r_ib (int x) { IB i = { x }; return i; } ID r_id (int x) { ID i; i.x = x; return i; } ID2 r_id2 (int x) { ID2 i; i.x = x; return i; } CB r_cb (int x) { CB c = { (char) x }; return c; } CD r_cd (int x) { CD c; c.c = x; c.d = x + 1; return c; }
NT r_nt (int x) { return NT (x); } int v_nt (int a, NT n, int b) { return a + n.x * 10 + b * 100; } TD r_td (int x) { return TD (x); } int v_td (TD t, int x) { return t.x * x; } MV r_mv (int x) { return MV (x); } int v_mv (int a, MV m) { return a + m.x; } PV r_pv (int x) { return PV (x, x + 1); } int v_pv (int x, PV p) { return x * 1000 + p.sum (); } FS r_fs (int x) { FS f; f.x = x; f.f = x + .5f; return f; } EE r_ee (int x) { EE e; e.c = x; return e; }
EC r_ec (int x) { return x ? EC::y : EC::x; } int v_ec (EC a, EL l, EC b) { return a == EC::x && l == EL::big && b == EC::y; } EL r_el () { return EL::big; } SEC r_sec (int x) { SEC s = { x ? EC::y : EC::x }; return s; } SEC2 r_sec2 (int) { SEC2 s = { EC::x, EC::y }; return s; } SEU r_seu (int) { SEU s = { eu }; return s; } BF r_bf (int x) { BF b; b.a = x; b.b = true; b.c = EC::y; return b; }
bool r_bool (int x) { return x & 256; } int v_bool (bool a, char b, signed char c, short d) { return a * 1000 + b * 100 + c * 10 + d; } wchar_t r_wc (int x) { return x; } char16_t r_c16 (int x) { return x; } decltype (nullptr) r_null () { return nullptr; } int &r_ref (int *p) { return *p; } int v_rref (int &&x) { return x++; }
ptrdiff_t r_pd (int *a, int *b, size_t s) { return a - b + s; }
#ifdef __ARM_NEON__
int m_neon (int8x8_t a, uint32x4_t b, float32x2_t c, poly8x8_t d, poly16x8_t f, float32x4x2_t g) { return vget_lane_s8 (a, 1) + vgetq_lane_u32 (b, 2) + (int) vget_lane_f32 (c, 1) + vget_lane_p8 (d, 0) + vgetq_lane_p16 (f, 7) + (int) vgetq_lane_f32 (g.val[1], 3); }
#endif
int m_types (size_t a, ptrdiff_t b, wchar_t c, long double d, __fp16 *e, signed char f, va_list g, long h, unsigned long long i) { return a + b + c + (int) d + (e != 0) + f + va_arg (g, int) + h + (int) i; }
