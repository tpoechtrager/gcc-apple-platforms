// CoreAnalytics for the linker of Xcode, which reports how it was used. The events go nowhere here.
#define EXPORT __attribute__((visibility("default")))

EXPORT void analytics_send_event_lazy(const char* name, void* block) {
  (void)name;
  (void)block;
}
