/* Stand-in for Apple's private header: the key of the SJLJ chain is one variable. */
extern void* __sjlj_chain;
#define __PTK_LIBC_DYLD_Unwind_SjLj_Key 0
#define _pthread_getspecific_direct(K) (__sjlj_chain)
#define _pthread_setspecific_direct(K, V) (__sjlj_chain = (V))
