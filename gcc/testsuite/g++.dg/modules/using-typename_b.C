// { dg-additional-options "-fmodules" }

import using_typename;

D<Base>::mt d;
U<Base>::mt u;
P<Base>::mt p;
int g = D<Base> ().get ();
U<Empty> empty;
U<Empty>::mt no;		// { dg-error "'mt'" }
