
/* Run the constructors of a static program, like dyld does for __mod_init_func. */
typedef void (*initfn)(int, char**, char**);
extern initfn mod_start[] __asm("section$start$__DATA$__mod_init_func");
extern initfn mod_end[] __asm("section$end$__DATA$__mod_init_func");

/* GCC -static puts them into __TEXT,__constructor. */
extern initfn ctor_start[] __asm("section$start$__TEXT$__constructor");
extern initfn ctor_end[] __asm("section$end$__TEXT$__constructor");

void run_mod_init(void) {
  for (initfn* p = mod_start; p < mod_end; p++)
    (*p)(0, 0, 0);
  for (initfn* p = ctor_start; p < ctor_end; p++)
    (*p)(0, 0, 0);
}

/* Dyld-linked programs: the loader writes the initializers of the program here: the range of its
   __mod_init_func (start address, number of pointers) and of its __init_offsets (start address, number of
   32-bit offsets from the mach header, address of the mach header). start_dyn calls run_mod_init_dyn. */
unsigned long emu_mod_init[5];

/* The same for the dylibs of the program, in the order of their initialization (the loader writes the ones that have
   initializers, an entry without a mach header ends the list). They run before the program's. */
unsigned long emu_dep_init[256][5];
static void run_init_entry(unsigned long* e);

void run_mod_init_dyn(void) {
  for (int k = 0; k < 256 && emu_dep_init[k][4]; k++)
    run_init_entry(emu_dep_init[k]);
  run_init_entry(emu_mod_init);
}

static void run_init_entry(unsigned long* e) {
  initfn* p = (initfn*)e[0];
  unsigned* o = (unsigned*)e[2];

  for (unsigned long i = 0; i < e[1]; i++)
    p[i](0, 0, 0);
  for (unsigned long i = 0; i < e[3]; i++)
    ((initfn)(e[4] + o[i]))(0, 0, 0);
}
