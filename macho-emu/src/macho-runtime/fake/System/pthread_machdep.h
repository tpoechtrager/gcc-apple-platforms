/* Stand-in for Apple's private header: the chain of SJLJ frames is one variable of each thread. */
extern void** emu_sjlj_slot(void);
#define __PTK_LIBC_DYLD_Unwind_SjLj_Key 0
#define _pthread_getspecific_direct(K) (*emu_sjlj_slot())
#define _pthread_setspecific_direct(K, V) (*emu_sjlj_slot() = (V))
