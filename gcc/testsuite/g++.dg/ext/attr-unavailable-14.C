// Uses of unavailable declarations in system headers are not errors.
// { dg-do compile }

#include "attr-unavailable-14.h"

void
use_in_user_code (holder h)
{
  old_function ();	// { dg-error "'void old_function\\(\\)' is unavailable" }
  h.member ();		// { dg-error "'void holder::member\\(\\)' is unavailable" }
  holder::data = 0;	// { dg-error "'holder::data' is unavailable" }
  old_type *p = 0;	// { dg-error "'old_type' is unavailable" }

  // A macro of a system header expanded here is a use here.
  CALL_OLD_FUNCTION ();	// { dg-error "'void old_function\\(\\)' is unavailable" }

  use_in_template (h);
}
