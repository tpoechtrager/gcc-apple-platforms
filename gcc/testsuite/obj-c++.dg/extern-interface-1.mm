/* 'extern' may stand before or after the attributes of @interface,
   @protocol and @implementation, as in Objective-C.  */
/* { dg-do compile } */
/* { dg-additional-options "-Wno-objc-root-class" } */

#define EXPORT extern __attribute__((visibility("default")))

extern @protocol P @end
EXPORT @interface A @end
extern @implementation A @end

__attribute__((deprecated)) extern @interface B @end
extern __attribute__((deprecated)) @interface C @end
extern __attribute__((unavailable)) @protocol U @end

extern "C" {
EXPORT @interface D @end
extern @protocol Q @end
__attribute__((deprecated)) extern @protocol R;
@class E;
extern @implementation D @end
}

extern "C" @interface F @end
extern "C" __attribute__((deprecated)) @interface G @end

B *b; /* { dg-warning "'B' is deprecated" } */
C *c; /* { dg-warning "'C' is deprecated" } */
G *g; /* { dg-warning "'G' is deprecated" } */
id<U> u; /* { dg-error "protocol 'U' is unavailable" } */
