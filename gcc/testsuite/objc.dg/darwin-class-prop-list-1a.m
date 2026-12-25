/* { dg-do compile { target { ! *-*-* } } } */
/* Second file of darwin-class-prop-list-1.m.  */

#include "darwin-class-prop-list-1.h"

@interface R (C)
@property int b;
@end

@implementation R (C)
@dynamic b;
@end
