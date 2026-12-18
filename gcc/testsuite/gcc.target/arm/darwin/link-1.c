/* Test that a dynamic library with all kinds of references links without
   warnings, such as those about text relocations.  */
/* { dg-do link } */
/* { dg-options "-O2 -marm -dynamiclib -install_name /libt.dylib -nodefaultlibs -lSystem" } */

extern int puts (const char *);
extern int abs (int);

int defined = 1;
static int local = 2;
int common __attribute__ ((common));
int weak __attribute__ ((weak)) = 3;
int hidden __attribute__ ((visibility ("hidden"))) = 4;
int __attribute__ ((weak)) weakfn (void) { return local++; }
static int localfn (int x) { return x + defined; }

int (*const table[]) (int) = { localfn, abs };
void *data[] = { &common, &weak, &data, (void *) puts, (void *) weakfn };

int
f (int i)
{
  puts ("text");
  return table[i] (common + weak + hidden) + weakfn () + (data[i] == (void *) puts);
}
