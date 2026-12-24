// The implicit constructors that are declared to see whether they are deleted
// must not make a class look incompatible with C.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-Wnon-c-typedef-for-linkage" }

typedef struct
{
  union
  {
    struct { const void *content; } put;
  };
} Op;

extern Op op;
