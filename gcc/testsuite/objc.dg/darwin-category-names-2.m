/* Each category_t points to the property list of its category.  The number of
   entries tells the lists apart.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

@interface R { Class isa; int _a; } @property int a; @end
@implementation R @synthesize a = _a; @end
@interface R (C) @property int b; @property int c; @end
@implementation R (C) @dynamic b, c; @end
@interface R (D) @property int d; @property int e; @property int f; @end
@implementation R (D) @dynamic d, e, f; @end

/* { dg-final { scan-assembler {OBJC_ClassPropList_R:\n[ \t]*\.(?:long|word)[ \t]+(?:8|16)[^\n]*\n[ \t]*\.(?:long|word)[ \t]+1[^0-9]} } } */
/* { dg-final { scan-assembler {OBJC_CategoryPropList_R\.C:\n[ \t]*\.(?:long|word)[ \t]+(?:8|16)[^\n]*\n[ \t]*\.(?:long|word)[ \t]+2[^0-9]} } } */
/* { dg-final { scan-assembler {OBJC_CategoryPropList_R\.D:\n[ \t]*\.(?:long|word)[ \t]+(?:8|16)[^\n]*\n[ \t]*\.(?:long|word)[ \t]+3[^0-9]} } } */
/* { dg-final { scan-assembler {\.(?:long|word|quad)[ \t]+[_L]+OBJC_CategoryPropList_R\.C\n} } } */
/* { dg-final { scan-assembler {\.(?:long|word|quad)[ \t]+[_L]+OBJC_CategoryPropList_R\.D\n} } } */
