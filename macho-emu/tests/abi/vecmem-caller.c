typedef int v4si __attribute__ ((vector_size (16)));
#ifdef __ARM_NEON__
typedef short v4hi __attribute__ ((vector_size (8)));
#else
typedef int v4hi __attribute__ ((vector_size (8)));
#endif
typedef float v4sf __attribute__ ((vector_size (16)));
struct S { char c; v4si v; v4hi h; };
extern v4si local_array (v4si, v4si), spills (v4si, v4si, v4si, v4si), in_struct (struct S, struct S);
extern int on_stack (int, int, int, int, v4si, v4hi, v4si, v4sf), vavec (int, ...);
int printf (const char *, ...);
static int bad;
#define CKV(E, A, B, C, D) do { v4si r_ = (E); if (r_[0] != (A) || r_[1] != (B) || r_[2] != (C) || r_[3] != (D)) { printf ("%s: %d %d %d %d\n", #E, r_[0], r_[1], r_[2], r_[3]); bad++; } } while (0)
int main (void)
{
  v4si x = { 1, 2, 3, 4 }, y = { 10, 20, 30, 40 }, z = { 5, 6, 7, 8 }, w = { 9, 8, 7, 6 };
  v4hi h = { 1, 2 };
  v4sf f = { 1.5f, 2.5f, 3.5f, 4.5f };
  struct S s1 = { 1, x, h }, s2 = { 2, y, h };
  CKV (local_array (x, y), 15 * 1 + 50, 15 * 2 + 100, 15 * 3 + 150, 15 * 4 + 200);
  CKV (spills (x, y, z, w), 110, 180, 254, 366);
  if (on_stack (1, 2, 3, 4, x, h, z, f) != 10 + 1 + 4 + 2 + 7 + 2)
    { printf ("on_stack\n"); bad++; }
  CKV (in_struct (s1, s2), 1 + 10 + 1 + 3, 2 + 20 + 2 + 3, 3 + 30 + 1 + 3, 4 + 40 + 2 + 3);
  if (vavec (3, x, y, z) != (1 + 4) + (10 + 40) + (5 + 8))
    { printf ("vavec\n"); bad++; }
  return bad != 0;
}
