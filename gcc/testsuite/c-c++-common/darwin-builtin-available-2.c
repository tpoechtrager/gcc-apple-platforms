/* The errors of __builtin_available.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "" } */

int r;

void
f (void)
{
  r = __builtin_available (); /* { dg-error "expected a platform name" } */
}

void
g (void)
{
  r = __builtin_available (macOS 12); /* { dg-error "missing .\\*. in the list of platforms" } */
  r = __builtin_available (*, *); /* { dg-error ".\\*. appears more than once" } */
  r = __builtin_available (macOS 12, macosx 13, *); /* { dg-error "platform .macosx. appears more than once" } */
  r = __builtin_available (maccatalyst 14, macCatalyst 15, *); /* { dg-error "platform .macCatalyst. appears more than once" } */
  r = __builtin_available (foo 1); /* { dg-error "unrecognized platform name .foo." } */
  r = __builtin_available (xros 2, *); /* { dg-error "unrecognized platform name .xros." } */
  r = __builtin_available (TvOS 2, *); /* { dg-error "unrecognized platform name .TvOS." } */
  r = __builtin_available (macCatalyst_app_extension 2, *); /* { dg-error "unrecognized platform name" } */
  r = __builtin_available (macOS 1.2.3.4, *); /* { dg-error ".1\\.2\\.3\\.4. is not a version" } */
  r = __builtin_available (macOS 12., *); /* { dg-error "is not a version" } */
  r = __builtin_available (macOS 12u, *); /* { dg-error "is not a version" } */
  r = __builtin_available (macOS 0x10, *); /* { dg-error "is not a version" } */
  r = __builtin_available (iOS 1e3, *); /* { dg-error "is not a version" } */
  r = __builtin_available (macOS 0, *); /* { dg-error "the version .0. is zero" } */
  r = __builtin_available (macOS 0.0, *); /* { dg-error "is zero" } */
  r = __builtin_available (anyAppleOS 25.9, *); /* { dg-error "version of .anyAppleOS. must be 26\\.0 or later" } */
  r = __builtin_available (macOS 1_2.3, *); /* { dg-warning "mixes the separators" } */
}

void
h1 (void)
{
  r = __builtin_available (macOS, *); /* { dg-error "expected a version" } */
}

void
h2 (void)
{
  r = __builtin_available (macOS "12", *); /* { dg-error "expected a version" } */
}

void
h3 (void)
{
  r = __builtin_available (macOS (12), *); /* { dg-error "expected a version" } */
}

void
h4 (void)
{
  r = __builtin_available (12, *); /* { dg-error "expected a platform name" } */
}

void
h5 (void)
{
  r = __builtin_available (macOS 12, *,); /* { dg-error "expected a platform name" } */
}

void
h6 (void)
{
  r = __builtin_available (macOS 12 *); /* { dg-error "expected .\\)." } */
}

void
h7 (void)
{
  r = __builtin_available; /* { dg-error "expected .\\(." } */
}

/* The numbers after a check are numbers again.  */
double
i (void)
{
  return __builtin_available (macOS 12, *) + 1.5 + 2;
}
