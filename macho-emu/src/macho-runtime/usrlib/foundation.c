// Foundation and CoreFoundation for the programs of macOS that import a few of their classes without
// using them in the normal case (usrlib/objc.c): the classes of ld that read a JSON file. Each class
// is a block of zeros that has a name. FOUNDATION_CLASSES lists the classes of the library that
// this file is compiled for (-DFOUNDATION_CLASSES='X(NSString) X(NSNumber)').
#define EXPORT __attribute__((visibility("default")))
#define X(name) EXPORT char emu_class_##name[64] __asm__("_OBJC_CLASS_$_" #name);
FOUNDATION_CLASSES
#undef X
