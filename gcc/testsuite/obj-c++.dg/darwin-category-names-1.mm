/* The metadata tables of a category have names of their own: they collide
   neither with those of the class nor with those of another category.  */
/* { dg-do assemble { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

@protocol P @end

/* A class and a category on it with properties.  */
@interface R { Class isa; int _a; } @property int a; @end
@implementation R @synthesize a = _a; @end
@interface R (C) <P> @property int b; @end
@implementation R (C) @dynamic b; @end
@interface R (D) @property int d; @end
@implementation R (D) @dynamic d; @end

/* Two categories on a class that is implemented elsewhere.  */
@interface S { Class isa; } @end
@interface S (C) @property int b; @end
@implementation S (C) @dynamic b; @end
@interface S (D) @property int d; @end
@implementation S (D) @dynamic d; @end

/* "class_category" is the same for both.  */
@interface A { Class isa; } @end
@interface A_B { Class isa; } @end
@interface A (B_C) <P> @property int x; - (void)m; + (void)c; @end
@implementation A (B_C) @dynamic x; - (void)m {} + (void)c {} @end
@interface A_B (C) <P> @property int y; - (void)m; + (void)c; @end
@implementation A_B (C) @dynamic y; - (void)m {} + (void)c {} @end

/* "category_on_class" is the same for both.  */
@interface Z { Class isa; } @end
@interface Y_on_Z { Class isa; } @end
@interface Y_on_Z (X) - (void)m; @end
@implementation Y_on_Z (X) - (void)m {} @end
@interface Z (X_on_Y) - (void)m; @end
@implementation Z (X_on_Y) - (void)m {} @end
