/* A @defs structure has the members of a class where its ivars are.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

@interface Root { Class isa; } @end
@implementation Root @end

@interface A : Root { @public void *p; unsigned f : 1; } @end
@implementation A @end

@interface B : A { @public unsigned g : 2; char c; } @end
@implementation B @end

typedef struct { @defs (B) } B_t;

#ifdef __LP64__
#define C_OFFSET 18
#elif defined (__i386__)
/* The fragile ABI of i386 does not pad the ivars of a superclass.  */
#define C_OFFSET 9
#else
#define C_OFFSET 13
#endif

extern char check_offset[__builtin_offsetof (B_t, c) == C_OFFSET ? 1 : -1];
extern char check_size[sizeof (B_t) == sizeof (B) ? 1 : -1];

/* The padding does not show up in the encoding.  */
const char *encoding = @encode (B_t);

/* { dg-final { scan-assembler {\{\?=#\^vb1b2c\}} } } */
