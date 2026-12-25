// A block pointer converts to void *, but a void * does not convert to a
// block pointer, and a conditional expression does not mix a block pointer
// with another pointer, as in Clang.
// { dg-do compile }

typedef void (^B) ();
typedef int (^B2) (int);

void
conversions (B b, void *v, const void *cv, int *ip, bool c)
{
  void *p1 = b;
  const void *p2 = b;
  void *p3 = (void *) b;
  void *p4 = static_cast<void *> (b);
  void *p4a = static_cast<void *> (^{ });
  void *p5 = reinterpret_cast<void *> (b);
  const void *p6 = static_cast<const void *> (b);
  B b1 = (B) v;
  B b2 = reinterpret_cast<B> (v);
  B b3 = v;			// { dg-error "invalid conversion" }
  B b4 = static_cast<B> (v);	// { dg-error "invalid 'static_cast'" }
  int *p7 = b;			// { dg-error "cannot convert|invalid conversion" }
  (void) (b == v);		// { dg-error "invalid operands to binary expression" }
  (void) (cv == b);		// { dg-error "invalid operands to binary expression" }
  (void) (b == ip);		// { dg-error "invalid operands to binary expression" }
  (void) (c ? b : b);
  (void) (c ? b : ^{ });
  (void) (c ? b : v);		// { dg-error "incompatible operand types" }
  (void) (c ? cv : b);		// { dg-error "incompatible operand types" }
  (void) (c ? b : 0);		// { dg-error "incompatible operand types" }
#if __cplusplus >= 201103L
  (void) (c ? nullptr : b);	// { dg-error "incompatible operand types" "" { target c++11 } }
#endif
  (void) (c ? ip : b);		// { dg-error "incompatible operand types" }
  (void) p1; (void) p2; (void) p3; (void) p4; (void) p4a; (void) p5; (void) p6;
  (void) b1; (void) b2; (void) b3; (void) b4; (void) p7;
}

void
call (void *, const void *);

void
args (B b)
{
  call (b, b);
}
