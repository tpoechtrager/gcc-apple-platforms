// Characters that are not valid in identifiers may stand in the text of a
// pragma that nothing evaluates, as in "#pragma mark" lines of SDK headers.
// { dg-do compile }
// { dg-additional-options "-finput-charset=UTF-8 -save-temps" }

#pragma mark - Modifying the Node′s Transform
#pragma mark • Targets
#pragma unknown_pragma Node′s
#pragma GCC unknown Node′s
_Pragma ("unknown_pragma Node′s")

int x;

#define M(a′b) 1 // { dg-error "not valid in an identifier|expected" }
