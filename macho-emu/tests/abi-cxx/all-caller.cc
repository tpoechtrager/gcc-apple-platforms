#include "cxx.h"
extern "C" {
void *a_c1 (void *, int) __asm__ ("__ZN1AC1Ei"); void *a_c2 (void *, int) __asm__ ("__ZN1AC2Ei"); void *a_d1 (void *) __asm__ ("__ZN1AD1Ev"); void *a_d2 (void *) __asm__ ("__ZN1AD2Ev");
void *vd_c1 (void *) __asm__ ("__ZN2VDC1Ev"); void *vd_d1 (void *) __asm__ ("__ZN2VDD1Ev"); void *c_c1 (void *) __asm__ ("__ZN1CC1Ev"); void *c_d1 (void *) __asm__ ("__ZN1CD1Ev");
}
static int mt (int x, ...) { va_list ap; va_start (ap, x); __fp16 h = 0; int r = m_types (1, 2, 3, 4.0L, &h, 5, ap, 6, 7); va_end (ap); return r; }
static void clear () { log_n = 0; }
static bool is (int n, ...) { va_list ap; va_start (ap, n); bool ok = n == log_n; for (int i = 0; ok && i < n; i++) ok = log_v[i] == va_arg (ap, int); va_end (ap); if (!ok) { for (int i = 0; i < log_n; i++) printf ("%d ", log_v[i]); printf ("\n"); } return ok; }
struct DC : C { int dc; int fc () { return 4321; } int fb (int x) { return x + 5; } };
struct DVD : VD { int dvd; DVD () : dvd (8) { log (90); } ~DVD () { log (91); } int fv () { return 9999; } DVD *selfv () { return this; } };
int main ()
{
  int mem[64];
  /* this returned */
  CHECK (a_c1 (mem, 5) == mem); CHECK (a_d1 (mem) == mem); CHECK (a_c2 (mem, 5) == mem); CHECK (a_d2 (mem) == mem); CHECK (vd_c1 (mem) == mem); CHECK (vd_d1 (mem) == mem); CHECK (c_c1 (mem) == mem); CHECK (c_d1 (mem) == mem);
  clear (); { C c (4); CHECK (c.a == 4 && c.b == 10 && c.c == 5); CHECK (c.fa (1) == 501); A copy (c); CHECK (copy.a == 5); } CHECK (is (8, 2, 5, 8, 3, 4, 9, 6, 4));
  clear (); { C c; } CHECK (is (6, 1, 5, 7, 9, 6, 4));
  clear (); { VD d; } CHECK (is (10, 10, 13, 15, 1, 17, 19, 4, 16, 14, 12));
  clear (); B *b = new_c_as_b (); CHECK (b->fb (1) == 20001); CHECK (call_fb (b, 2) == 20002); CHECK (b->selfb () == b && call_selfb (b) == b); Big big = b->big (3); CHECK (big.v[0] == 3 && big.v[1] == 10 && big.v[2] == 20 && big.v[4] == 9); CHECK (call_big (b) == 93); clear (); delete b; CHECK (is (3, 9, 6, 4));
  { DC dc; B *q = &dc; CHECK (call_fb (q, 1) == 6); CHECK (call_selfb (q) == q); CHECK (call_self (&dc) == &dc); CHECK (call_big (q) == 93); CHECK (call_pmc (&dc, pmc (1)) == 4321); }
  clear (); del_b (new DC); CHECK (is (6, 1, 5, 7, 9, 6, 4));
  clear (); V *v = new_vd_as_v (); CHECK (v->fv () == 630); VD *vd = dynamic_cast<VD *> (v); CHECK (vd && vd->xd == 60 && vd->vl == 31 && vd->x1 == 40 && vd->x2 == 50); CHECK (v->selfv () == v && vd->selfv () == vd); CHECK (call_selfv (v) == v); CHECK (call_fv (v) == 630); clear (); delete v; CHECK (is (5, 19, 4, 16, 14, 12));
  VB2 *w = new_vd_as_vb2 (); CHECK (w->f2 () == 59); CHECK (w->fv () == 97); CHECK (w->v == 7); CHECK (cross (w) != 0 && cross (w)->fa (1) == 18); delete w;
  A *va = new_vd_as_a (); CHECK (va->fa (1) == 20 && call_fa (va, 1) == 20); clear (); delete va; CHECK (is (5, 19, 4, 16, 14, 12));
  { clear (); DVD *d = new DVD; CHECK (call_fv (d) == 9999 && call_selfv (d) == d && call_fa (d, 1) == 62); CHECK (v_to_vd (d) == d && most (d) == d); del_v (d); CHECK (is (12, 10, 13, 15, 1, 17, 90, 91, 19, 4, 16, 14, 12)); }
  { Inl *i = new Inl; CHECK (i->fi () == 77 && call_fv (i) == 777); del_v (i); V *j = new_inl_as_v (); CHECK (j->fv () == 777); Inl *k = dynamic_cast<Inl *> (j); CHECK (k && k->fi () == 77); delete j; }
  { Z2 z; z.z2 = 8; CHECK (zcall (&z) == 508); }
  /* arrays */
  live = 0;
  { E1 *p = new_e1 (5); CHECK (live == 5); size_t *s = (size_t *) p; CHECK (s[-1] == 5 && s[-2] == 1); delete[] p; CHECK (live == 0); p = new E1[6]; CHECK (live == 6); s = (size_t *) p; CHECK (s[-1] == 6 && s[-2] == 1); del_e1 (p); CHECK (live == 0); }
  { E12 *p = new_e12 (5); delete[] p; CHECK (live == 0); p = new E12[6]; size_t *s = (size_t *) p; CHECK (s[-1] == 6 && s[-2] == 12); del_e12 (p); CHECK (live == 0); }
  { E12 (*p)[2] = new_e12x (3); CHECK (live == 6); size_t *s = (size_t *) p; CHECK (s[-1] == 6 && s[-2] == 12); delete[] p; CHECK (live == 0); p = new E12[2][2]; s = (size_t *) p; CHECK (s[-1] == 4 && s[-2] == 12); del_e12x (p); CHECK (live == 0); }
  { ED *p = new_ed (5); delete[] p; CHECK (live == 0); p = new ED[6]; del_ed (p); CHECK (live == 0); }
  { EN *p = new_en (5); size_t *s = (size_t *) p; CHECK (s[-4] == 16 && s[-3] == 5); delete[] p; CHECK (live == 0); p = new EN[6]; CHECK (live == 6); del_en (p); CHECK (live == 0); }
  { ES *p = new_es (5); delete[] p; CHECK (last_del == 28); p = new ES[7]; del_es (p); CHECK (last_del == 36); }
  /* member pointers */
  { C c (3); CHECK ((c.*pma ()) (1) == 401); CHECK ((c.*pmc (1)) () == 4); CHECK (pmc (0) == 0 && null_pmc (0) && !null_pmc (&C::fc)); CHECK ((c.*pmb ()) (1) == 4001); CHECK (c.*pdc (0) == 3 && c.*pdc (1) == 10 && c.*pdc (2) == 4); CHECK (pdc (3) == 0 && null_pdc (0) && !null_pdc (&C::a)); CHECK (get_pdc (&c, &C::b) == 10);
    CHECK ((c.*pmci (0)) (1) == 401 && (c.*pmci (1)) (1) == 4001 && (c.*pmci (2)) (1) == 4001); CHECK (call_pmci (&c, &C::fa) == 403 && call_pmci (&c, static_cast<PMCI> (&B::fb)) == 4003); CHECK (pmci (0) == static_cast<PMCI> (&A::fa)); CHECK (eq_pmci (pmci (1), static_cast<PMCI> (&B::fb))); CHECK (pmci (3) == 0);
    HasPM h = { 1, &C::fa, &C::c, 5 }; HasPM g = haspm (h); CHECK (g.c == 2 && g.e == 4 && g.p == h.p && g.d == h.d && sizeof (HasPM) == 20);
    int (Plain::*pf) (int) const = &Plain::pf; int (Plain::*pg) (int) = &Plain::pg; Plain p = { 5 }; CHECK ((p.*pf) (1) == 6 && (p.*pg) (1) == 4); }
  /* guards, coalescing */
  { int a = inl_static (); CHECK (a == callee_inl () && a == inl_static ()); CHECK (*Tm<short>::ptr () == callee_tm ()); CHECK (&Tm<int>::sd == callee_sd ()); CHECK (Tm<int>::sd > 0); CHECK (callee_coalesced () == coalesced && callee_coalesced () (2) == 7); CHECK (callee_ga () == &ga () && ga ().g == callee_ga ()->g); }
  /* rtti */
  { Local1 *l = callee_local2 (); CHECK (dynamic_cast<Local2 *> (l)); CHECK (typeid (*l) == typeid (Local2) && ti_local2 () == typeid (Local2)); delete l; A *a = new C; CHECK (dynamic_cast<C *> (a) == to_c (a) && to_c (a)); CHECK (typeid (*a) == typeid (C) && tid (*a) == typeid (C)); CHECK (__builtin_strcmp (a->name (), "C") == 0); del_a (a); a = new_a (3); CHECK (!to_c (a) && !dynamic_cast<C *> (a)); delete a; }
  /* values */
  { Empty e; Empty2 e2; CHECK (v_empty (1, e, 2) == 12 && v_empty2 (e2, e, 3) == 3); r_empty (); CHECK (r_eb (5).x == 5 && r_ib (6).x == 6 && r_id (7).x == 7 && r_id2 (8).x == 8 && r_cb (9).c == 9 && r_cd (9).d == 10);
    clear (); { NT n = r_nt (5); CHECK (n.x == 5); CHECK (v_nt (1, n, 2) == 261); } CHECK (is (4, 70, 71, 72, 72));
    CHECK (r_td (4).x == 4 && v_td (TD (5), 6) == 30); CHECK (r_mv (3).x >= 3); CHECK (v_mv (1, MV (2)) >= 3); CHECK (r_pv (2).sum () == 35 && v_pv (1, PV (1, 2)) == 1018); FS f = r_fs (3); CHECK (f.x == 3 && f.f == 3.5f); CHECK (r_ee (7).c == 7);
    CHECK (r_ec (0) == EC::x && r_ec (1) == EC::y && v_ec (EC::x, EL::big, EC::y) && r_el () == EL::big); CHECK (r_sec (1).e == EC::y && r_sec2 (0).b == EC::y && r_seu (0).e == eu); BF b = r_bf (-3); CHECK (b.a == -3 && b.b && b.c == EC::y);
    CHECK (r_bool (256) == true && !r_bool (1)); CHECK (v_bool (true, -1, -2, -3) == 1000 - 100 - 20 - 3); CHECK (r_wc (-5) == -5 && r_c16 (0x12345) == 0x2345 && r_null () == nullptr); int x = 3; r_ref (&x) = 4; CHECK (x == 4 && v_rref (5) == 5); int arr[5]; CHECK (r_pd (arr + 4, arr, 2) == 6); }
  /* mangling */
#ifdef __ARM_NEON__
  { float32x4x2_t g = { { vdupq_n_f32 (1), vdupq_n_f32 (64) } }; CHECK (m_neon (vdup_n_s8 (1), vdupq_n_u32 (2), vdup_n_f32 (4), vdup_n_p8 (8), vdupq_n_p16 (32), g) == 111); CHECK (mt (0, 8) == 1 + 2 + 3 + 4 + 1 + 5 + 8 + 6 + 7); }
#endif
  return 0;
}
