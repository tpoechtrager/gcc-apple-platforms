/* SVE types are not among the small vectors that Darwin returns in wider
   lanes, also when their size is fixed to 256 bits.  */
/* { dg-do compile } */
/* { dg-options "-O2 -march=armv8.2-a+sve2p1 -msve-vector-bits=256" } */
/* { dg-final { check-function-bodies "**" "" "" } } */

#include <arm_sve.h>

typedef svbool_t P __attribute__ ((arm_sve_vector_bits (256)));
typedef svint8_t V __attribute__ ((arm_sve_vector_bits (256)));

/*
** fp:
**	ret
*/
P
fp (P x)
{
  return x;
}

/*
** fv:
**	ret
*/
V
fv (V x)
{
  return x;
}

/*
** fsp:
**	ret
*/
svbool_t
fsp (svbool_t x)
{
  return x;
}

/*
** fc:
**	ret
*/
svcount_t
fc (svcount_t x)
{
  return x;
}
