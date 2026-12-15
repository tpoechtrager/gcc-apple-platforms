typedef signed char v4qi __attribute__ ((vector_size (4)));
typedef short v2hi __attribute__ ((vector_size (4)));
typedef signed char v8qi __attribute__ ((vector_size (8)));
typedef short v4hi __attribute__ ((vector_size (8)));
typedef int v2si __attribute__ ((vector_size (8)));
typedef float v2sf __attribute__ ((vector_size (8)));
typedef signed char v16qi __attribute__ ((vector_size (16)));
typedef int v4si __attribute__ ((vector_size (16)));
typedef float v4sf __attribute__ ((vector_size (16)));
typedef long long v2di __attribute__ ((vector_size (16)));
typedef int v8si __attribute__ ((vector_size (32)));
typedef long long v4di __attribute__ ((vector_size (32)));

extern int printf (const char *, ...);
int bad;
extern v4qi id_v4qi (v4qi);
extern v4qi sum_v4qi (int, v4qi, int, v4qi);
extern int tail_v4qi (v4qi, int, int, int, int, int);
extern v2hi id_v2hi (v2hi);
extern v2hi sum_v2hi (int, v2hi, int, v2hi);
extern int tail_v2hi (v2hi, int, int, int, int, int);
extern v8qi id_v8qi (v8qi);
extern v8qi sum_v8qi (int, v8qi, int, v8qi);
extern int tail_v8qi (v8qi, int, int, int, int, int);
extern v4hi id_v4hi (v4hi);
extern v4hi sum_v4hi (int, v4hi, int, v4hi);
extern int tail_v4hi (v4hi, int, int, int, int, int);
extern v2si id_v2si (v2si);
extern v2si sum_v2si (int, v2si, int, v2si);
extern int tail_v2si (v2si, int, int, int, int, int);
extern v2sf id_v2sf (v2sf);
extern v2sf sum_v2sf (int, v2sf, int, v2sf);
extern int tail_v2sf (v2sf, int, int, int, int, int);
extern v16qi id_v16qi (v16qi);
extern v16qi sum_v16qi (int, v16qi, int, v16qi);
extern int tail_v16qi (v16qi, int, int, int, int, int);
extern v4si id_v4si (v4si);
extern v4si sum_v4si (int, v4si, int, v4si);
extern int tail_v4si (v4si, int, int, int, int, int);
extern v4sf id_v4sf (v4sf);
extern v4sf sum_v4sf (int, v4sf, int, v4sf);
extern int tail_v4sf (v4sf, int, int, int, int, int);
extern v2di id_v2di (v2di);
extern v2di sum_v2di (int, v2di, int, v2di);
extern int tail_v2di (v2di, int, int, int, int, int);
extern v8si id_v8si (v8si);
extern v8si sum_v8si (int, v8si, int, v8si);
extern int tail_v8si (v8si, int, int, int, int, int);
extern v4di id_v4di (v4di);
extern v4di sum_v4di (int, v4di, int, v4di);
extern int tail_v4di (v4di, int, int, int, int, int);
int main (void)
{
#ifdef __ARM_NEON__
  { v8qi a = { 1, 2, 3, 4, 5, 6, 7, 8 }, b = { 2, 4, 6, 8, 10, 12, 14, 16 }; v8qi r = id_v8qi (a); v8qi s = sum_v8qi (7, a, 3, b); int t = tail_v8qi (a, 1, 2, 3, 4, 5);
    int i;
    for (i = 0; i < 8; i++)
      { if (r[i] != a[i]) { printf ("id v8qi[%d]\n", i); bad++; }
        if (s[i] != a[i] + b[i]) { printf ("sum v8qi[%d]\n", i); bad++; } }
    if (t != 15 + (int) a[0]) { printf ("tail v8qi\n"); bad++; } }
#endif
#ifdef __ARM_NEON__
  { v4hi a = { 1, 2, 3, 4 }, b = { 2, 4, 6, 8 }; v4hi r = id_v4hi (a); v4hi s = sum_v4hi (7, a, 3, b); int t = tail_v4hi (a, 1, 2, 3, 4, 5);
    int i;
    for (i = 0; i < 4; i++)
      { if (r[i] != a[i]) { printf ("id v4hi[%d]\n", i); bad++; }
        if (s[i] != a[i] + b[i]) { printf ("sum v4hi[%d]\n", i); bad++; } }
    if (t != 15 + (int) a[0]) { printf ("tail v4hi\n"); bad++; } }
#endif
  { v2si a = { 1, 2 }, b = { 2, 4 }; v2si r = id_v2si (a); v2si s = sum_v2si (7, a, 3, b); int t = tail_v2si (a, 1, 2, 3, 4, 5);
    int i;
    for (i = 0; i < 2; i++)
      { if (r[i] != a[i]) { printf ("id v2si[%d]\n", i); bad++; }
        if (s[i] != a[i] + b[i]) { printf ("sum v2si[%d]\n", i); bad++; } }
    if (t != 15 + (int) a[0]) { printf ("tail v2si\n"); bad++; } }
  { v2sf a = { 1.5f, 2.5f }, b = { 2.5f, 4.5f }; v2sf r = id_v2sf (a); v2sf s = sum_v2sf (7, a, 3, b); int t = tail_v2sf (a, 1, 2, 3, 4, 5);
    int i;
    for (i = 0; i < 2; i++)
      { if (r[i] != a[i]) { printf ("id v2sf[%d]\n", i); bad++; }
        if (s[i] != a[i] + b[i]) { printf ("sum v2sf[%d]\n", i); bad++; } }
    if (t != 15 + (int) a[0]) { printf ("tail v2sf\n"); bad++; } }
#ifdef __ARM_NEON__
  { v16qi a = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 }, b = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32 }; v16qi r = id_v16qi (a); v16qi s = sum_v16qi (7, a, 3, b); int t = tail_v16qi (a, 1, 2, 3, 4, 5);
    int i;
    for (i = 0; i < 16; i++)
      { if (r[i] != a[i]) { printf ("id v16qi[%d]\n", i); bad++; }
        if (s[i] != a[i] + b[i]) { printf ("sum v16qi[%d]\n", i); bad++; } }
    if (t != 15 + (int) a[0]) { printf ("tail v16qi\n"); bad++; } }
#endif
  { v4si a = { 1, 2, 3, 4 }, b = { 2, 4, 6, 8 }; v4si r = id_v4si (a); v4si s = sum_v4si (7, a, 3, b); int t = tail_v4si (a, 1, 2, 3, 4, 5);
    int i;
    for (i = 0; i < 4; i++)
      { if (r[i] != a[i]) { printf ("id v4si[%d]\n", i); bad++; }
        if (s[i] != a[i] + b[i]) { printf ("sum v4si[%d]\n", i); bad++; } }
    if (t != 15 + (int) a[0]) { printf ("tail v4si\n"); bad++; } }
  { v4sf a = { 1.5f, 2.5f, 3.5f, 4.5f }, b = { 2.5f, 4.5f, 6.5f, 8.5f }; v4sf r = id_v4sf (a); v4sf s = sum_v4sf (7, a, 3, b); int t = tail_v4sf (a, 1, 2, 3, 4, 5);
    int i;
    for (i = 0; i < 4; i++)
      { if (r[i] != a[i]) { printf ("id v4sf[%d]\n", i); bad++; }
        if (s[i] != a[i] + b[i]) { printf ("sum v4sf[%d]\n", i); bad++; } }
    if (t != 15 + (int) a[0]) { printf ("tail v4sf\n"); bad++; } }
  { v2di a = { 1, 2 }, b = { 2, 4 }; v2di r = id_v2di (a); v2di s = sum_v2di (7, a, 3, b); int t = tail_v2di (a, 1, 2, 3, 4, 5);
    int i;
    for (i = 0; i < 2; i++)
      { if (r[i] != a[i]) { printf ("id v2di[%d]\n", i); bad++; }
        if (s[i] != a[i] + b[i]) { printf ("sum v2di[%d]\n", i); bad++; } }
    if (t != 15 + (int) a[0]) { printf ("tail v2di\n"); bad++; } }
  return bad != 0;
}
