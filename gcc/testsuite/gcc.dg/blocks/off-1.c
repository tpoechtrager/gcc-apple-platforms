/* Without -fblocks the extension is off and __BLOCKS__ is not defined.  */
/* { dg-do compile } */
/* { dg-options "-fno-blocks" } */

#ifdef __BLOCKS__
#error __BLOCKS__ defined
#endif

int __block;
void (^b) (void);	/* { dg-error "expected" } */
