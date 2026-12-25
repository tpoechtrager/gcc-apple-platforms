// Attributes can follow the ^ of a block literal and its parameters, and
// attributes of a block pointer variable keep it a block pointer (Clang).
// { dg-do compile { target c++11 } }
// { dg-additional-options "-Wall" }

int (^block) (int, const char *, ...)
  __attribute__ ((__format__ (__printf__, 2, 3)))
  = ^ __attribute__ ((__format__ (__printf__, 2, 3)))
      (int arg, const char *format, ...) { return 5; };

void (^sent) (int, const char *, ...) __attribute__ ((__sentinel__));

void
f ()
{
  const char str[] = "x";
  block (1, "%s", str);
  block (1, "%d", str);		// { dg-warning "format" }
  sent = ^ (int a, const char *b, ...) __attribute__ ((__sentinel__)) { };
  sent (1, "%s", (void *) 0);
  sent (1, "%s", 0);		// { dg-warning "missing sentinel" }
  ^ (void) __attribute__ ((__noreturn__)) { }(); // { dg-error "should not return" }
}

void
g ()
{
  void (^b) (int) = ^ __attribute__ ((__unused__)) (int a) { };
  b (1);
}
