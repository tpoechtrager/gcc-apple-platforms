/* Without -fblocks the nullability qualifiers are not known, except on Darwin,
   where they are always predefined.  */
/* { dg-do compile { target { ! *-*-darwin* } } } */
/* { dg-options "-fno-blocks" } */

int *_Nonnull p;	/* { dg-error "" } */
