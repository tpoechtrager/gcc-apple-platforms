/* A CFString literal must be a string constant.  */
/* { dg-do compile { target arm*-*-darwin* } } */

const void *
g (const char *p)
{
  return __builtin___CFStringMakeConstantString (p); /* { dg-error "not a string constant" } */
}
