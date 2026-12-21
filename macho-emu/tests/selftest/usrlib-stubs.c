// A program that imports what Xcode's ld takes from Objective-C, Foundation, CoreFoundation and CoreAnalytics: the
// stand-ins that build.sh puts into the runtime directory (usrlib/objc.c, foundation.c, coreanalytics.c). With
// -DLIBOBJC_ONLY (32-bit ARM, which has libobjc only) it checks the Objective-C calls on their own.
#ifndef LIBOBJC_ONLY
extern char OBJC_CLASS_NSString[] __asm__("_OBJC_CLASS_$_NSString");
extern char OBJC_CLASS_NSJSONSerialization[] __asm__("_OBJC_CLASS_$_NSJSONSerialization");
extern char OBJC_CLASS_NSNumber[] __asm__("_OBJC_CLASS_$_NSNumber");
extern char OBJC_CLASS_NSArray[] __asm__("_OBJC_CLASS_$_NSArray");
extern char OBJC_CLASS_NSDictionary[] __asm__("_OBJC_CLASS_$_NSDictionary");
extern char OBJC_CLASS_NSInputStream[] __asm__("_OBJC_CLASS_$_NSInputStream");
#endif
extern void* objc_msgSend(void*, const char*, ...);
extern void* objc_retain(void*);
extern void objc_release(void*);
extern void* objc_retainAutorelease(void*);
extern void* objc_claimAutoreleasedReturnValue(void*);
extern void* objc_retainAutoreleasedReturnValue(void*);
extern void* objc_unsafeClaimAutoreleasedReturnValue(void*);
extern void* objc_autoreleaseReturnValue(void*);
extern void* objc_retainAutoreleaseReturnValue(void*);
extern void* objc_autorelease(void*);
extern void* objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void*);
extern void* objc_opt_class(void*);
extern int objc_opt_isKindOfClass(void*, void*);
#ifndef LIBOBJC_ONLY
extern void analytics_send_event_lazy(const char*, void*);
#endif

int main(void) {
#ifdef LIBOBJC_ONLY
  static char c0[1], c1[1], c2[1], c3[1];
  void* classes[] = {c0, c1, c2, c3};
#else
  void* classes[] = {OBJC_CLASS_NSString, OBJC_CLASS_NSJSONSerialization, OBJC_CLASS_NSNumber,
                     OBJC_CLASS_NSArray,  OBJC_CLASS_NSDictionary,        OBJC_CLASS_NSInputStream};
#endif
  for (int i = 0; i < (int)(sizeof classes / sizeof *classes); i++)
    for (int j = 0; j < i; j++)
      if (classes[i] == classes[j])
        return 1; // every class is an object of its own

  if (objc_msgSend(classes[0], "stringWithUTF8String:", "x") != 0)
    return 2;
  void* pool = objc_autoreleasePoolPush();
  if (objc_retain(classes[1]) != classes[1] || objc_retainAutorelease(classes[2]) != classes[2] ||
      objc_claimAutoreleasedReturnValue(classes[3]) != classes[3])
    return 3;
  if (objc_retainAutoreleasedReturnValue(classes[0]) != classes[0] ||
      objc_unsafeClaimAutoreleasedReturnValue(classes[1]) != classes[1] ||
      objc_autoreleaseReturnValue(classes[2]) != classes[2] || objc_retainAutoreleaseReturnValue(classes[3]) != classes[3] ||
      objc_autorelease(classes[0]) != classes[0])
    return 5;
  objc_release(classes[1]);
  objc_autoreleasePoolPop(pool);
  if (objc_opt_class(classes[0]) != 0 || objc_opt_isKindOfClass(classes[0], classes[1]))
    return 4;
#ifndef LIBOBJC_ONLY
  analytics_send_event_lazy("com.apple.example", 0);
#endif
  return 0;
}
