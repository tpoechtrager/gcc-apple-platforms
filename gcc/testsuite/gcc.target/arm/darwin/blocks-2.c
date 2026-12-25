/* -fno-blocks turns the extension off on Darwin.  */
/* { dg-do compile } */
/* { dg-options "-fno-blocks" } */

#ifdef __BLOCKS__
# error "blocks are on"
#endif

int __block;
