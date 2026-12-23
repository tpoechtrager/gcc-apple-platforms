/* Tests for _FloatN / _FloatNx types: test max_align_t alignment.
   Before including this file, define WIDTH as the value N; define EXT
   to 1 for _FloatNx and 0 for _FloatN.  */

#define CONCATX(X, Y) X ## Y
#define CONCAT(X, Y) CONCATX (X, Y)
#define CONCAT3(X, Y, Z) CONCAT (CONCAT (X, Y), Z)

#if EXT
# define TYPE CONCAT3 (_Float, WIDTH, x)
#else
# define TYPE CONCAT (_Float, WIDTH)
#endif

#include <stddef.h>

/* max_align_t of arm64 Darwin is long double as in Clang, which is less
   aligned than the 128-bit types.  */
#if defined __APPLE__ && defined __aarch64__
# define NEEDED_ALIGN (_Alignof (TYPE) < 8 ? _Alignof (TYPE) : 8)
#else
# define NEEDED_ALIGN _Alignof (TYPE)
#endif

_Static_assert (_Alignof (max_align_t) >= NEEDED_ALIGN,
		"max_align_t must be at least as aligned as _Float* types");
