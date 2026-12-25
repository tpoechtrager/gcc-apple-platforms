/* __BLOCKS__ is defined with -fblocks.  */
/* { dg-do compile } */

#ifndef __BLOCKS__
#error __BLOCKS__ not defined
#endif

#if !__has_feature (blocks) || !__has_extension (blocks)
#error blocks is not a feature
#endif
