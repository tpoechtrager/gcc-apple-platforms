/* Walk the chain of the frame records.  */
/* { dg-do run } */
/* { dg-options "-O2 -marm -fomit-frame-pointer" } */
/* { dg-additional-sources emu-frame-record-2.c } */

#define SIDE a
#define MAIN
#include "emu-frame-record-1.h"
