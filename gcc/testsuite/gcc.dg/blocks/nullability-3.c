/* Without -fblocks the nullability qualifiers are not known.  */
/* { dg-do compile } */
/* { dg-options "-fno-blocks" } */

int *_Nonnull p;	/* { dg-error "" } */
