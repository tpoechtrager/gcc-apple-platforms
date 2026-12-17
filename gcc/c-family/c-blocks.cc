/* Blocks (-fblocks) for C and C++: types, block literals, __block
   variables and the helper functions, laid out as Clang does.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 3, or (at your option) any later
version.

GCC is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#include "config.h"
#include "system.h"
#include <string>
#include <map>
#include <vector>
#include "coretypes.h"
#include "backend.h"
#include "tm.h"
#include "tree.h"
#include "c-common.h"
#include "c-blocks.h"
#include "c-objc.h"
#include "stringpool.h"
#include "attribs.h"
#include "stor-layout.h"
#include "fold-const.h"
#include "varasm.h"
#include "cgraph.h"
#include "function.h"
#include "tree-iterator.h"
#include "langhooks.h"
#include "cgraph.h"
#include "toplev.h"
#include "target.h"
#include "function.h"

/* Flag values of the block runtime (Block_private.h).  */
#define BLOCK_HAS_COPY_DISPOSE (1 << 25)
#define BLOCK_IS_GLOBAL (1 << 28)
#define BLOCK_USE_STRET (1 << 29)
#define BLOCK_BYREF_HAS_COPY_DISPOSE (1 << 25)
#define BLOCK_FIELD_IS_BLOCK 7
#define BLOCK_FIELD_IS_BYREF 8
#define BLOCK_BYREF_CALLER 128

c_block_ctx *c_cur_block;

/* Return true if EXPR is a block literal that captures variables, which
   lives on the stack of the current function.  */

bool
c_block_stack_literal_p (tree expr)
{
  if (!expr)
    return false;
  for (;;)
    {
      if (CONVERT_EXPR_P (expr) || TREE_CODE (expr) == NON_LVALUE_EXPR)
	expr = TREE_OPERAND (expr, 0);
      else if (TREE_CODE (expr) == COMPOUND_EXPR)
	expr = TREE_OPERAND (expr, 1);
      else
	break;
    }
  if (TREE_CODE (expr) != ADDR_EXPR)
    return false;
  tree lit = TREE_OPERAND (expr, 0);
  if (!VAR_P (lit) || !DECL_ARTIFICIAL (lit) || TREE_STATIC (lit))
    return false;
  tree name = TYPE_NAME (TREE_TYPE (lit));
  if (!name || TREE_CODE (name) != TYPE_DECL || !DECL_NAME (name))
    return false;
  return !strncmp (IDENTIFIER_POINTER (DECL_NAME (name)), "__block_literal_",
		   strlen ("__block_literal_"));
}

/* Set by the C++ front end: a type that needs copy and dispose helpers,
   and the byref helper functions for a class type.  */
bool (*c_block_cxx_needs_helper) (tree);
tree (*c_block_cxx_byref_helper) (tree, bool);
void (*c_block_cxx_decl_hook) (tree);
bool (*c_block_cxx_fixed_enum_p) (tree);
bool (*c_block_cxx_base_field_p) (tree);
/* Make a variable that is only for the debug info a variable of the current
   scope or, with the second argument set, of the current function.  */
void (*c_block_bind_debug_decl) (tree, bool);

static int block_counter;

/* Extern runtime objects, created once.  */
static GTY(()) tree runtime_stack_block;
static GTY(()) tree runtime_global_block;
static GTY(()) tree runtime_assign_fn;
static GTY(()) tree runtime_dispose_fn;

static tree
get_identifier_attr (void)
{
  return get_identifier ("__block_pointer");
}

/* Return a block pointer type to the function type FNTYPE.  It is a
   variant of the pointer type with an attribute that affects the type
   identity, so that it is not compatible with a pointer to function.  */

tree
c_build_block_pointer_type (tree fntype)
{
  tree t = build_type_attribute_variant (build_pointer_type (fntype),
					 tree_cons (get_identifier_attr (),
						    NULL_TREE, NULL_TREE));
  /* Types are compared by their canonical type, and the canonical type
     of an attribute variant would be that of the plain pointer.  */
  if (!TYPE_STRUCTURAL_EQUALITY_P (t))
    TYPE_CANONICAL (t) = t;
  return t;
}

bool
c_block_pointer_type_p (const_tree type)
{
  return (type && TREE_CODE (type) == POINTER_TYPE
	  && lookup_attribute ("__block_pointer", TYPE_ATTRIBUTES (type)));
}

/* Check the operands of the binary operator CODE when one of them is a
   block pointer: only comparison for equality with a block pointer, a
   null pointer or void *, and the logical operators are valid, as in
   Clang.  Report an error and return true if they are not.  */

bool
c_block_invalid_binop (location_t loc, enum tree_code code, tree op0,
		       tree op1, bool complain)
{
  tree t0 = TREE_TYPE (op0), t1 = TREE_TYPE (op1);
  bool b0 = c_block_pointer_type_p (t0), b1 = c_block_pointer_type_p (t1);
  if (!b0 && !b1)
    return false;
  switch (code)
    {
    case TRUTH_ANDIF_EXPR:
    case TRUTH_ORIF_EXPR:
    case TRUTH_AND_EXPR:
    case TRUTH_OR_EXPR:
    case TRUTH_XOR_EXPR:
    case TRUTH_NOT_EXPR:
      return false;
    case EQ_EXPR:
    case NE_EXPR:
      {
	tree other = b0 ? op1 : op0;
	tree ot = TREE_TYPE (other);
	tree bt = b0 ? t0 : t1;
	if ((b0 && b1)
	    || (c_dialect_objc () && TREE_CODE (ot) == POINTER_TYPE
		&& (objc_block_conversion_p (ot, bt, false)
		    || objc_block_conversion_p (bt, ot, false)))
	    || (INTEGRAL_TYPE_P (ot) && integer_zerop (other))
	    || TREE_CODE (ot) == NULLPTR_TYPE
	    || (!c_dialect_cxx () && TREE_CODE (ot) == POINTER_TYPE
		&& VOID_TYPE_P (TREE_TYPE (ot))))
	  return false;
	break;
      }
    default:
      break;
    }
  if (complain)
    error_at (loc, "invalid operands to binary expression (%qT and %qT)",
	      t0, t1);
  return true;
}

/* Return true if a captured variable or __block variable of type TYPE
   needs the copy and dispose helpers.  */

bool
c_block_type_needs_helper (tree type)
{
  if (c_block_field_flags (type))
    return true;
  return c_block_cxx_needs_helper && c_block_cxx_needs_helper (type);
}

/* The flags that _Block_object_assign and _Block_object_dispose get for
   a captured or __block variable of type TYPE, or 0 if the runtime does
   not manage it.  A block pointer is a block and, in Objective-C, an
   object pointer is an object that the runtime retains if the program
   has set up a reference counting hook.  */

int
c_block_field_flags (tree type)
{
  if (c_block_pointer_type_p (type))
    return C_BLOCK_FIELD_IS_BLOCK;
  if (c_dialect_objc () && objc_is_object_ptr (type))
    return C_BLOCK_FIELD_IS_OBJECT;
  return 0;
}

static tree
make_field (const char *name, tree type)
{
  tree f = build_decl (UNKNOWN_LOCATION, FIELD_DECL, get_identifier (name),
		       type);
  DECL_ARTIFICIAL (f) = 1;
  return f;
}

static tree
chain_field (tree *head, tree *last, tree f)
{
  if (*last)
    DECL_CHAIN (*last) = f;
  else
    *head = f;
  *last = f;
  return f;
}

/* The name of the invoke function of a block like Clang's: __f_block_invoke,
   __f_block_invoke_2, ... for the blocks of the function f, nested blocks
   included.  Return false at file scope.  */

bool
c_block_invoke_name (std::string &result)
{
  static std::map<std::string, int> counters;
  tree fn = current_function_decl;
  if (!fn)
    return false;
  tree owner = c_dialect_cxx () ? DECL_ASSEMBLER_NAME (fn) : DECL_NAME (fn);
  if (!owner)
    return false;
  const char *o = IDENTIFIER_POINTER (owner);
  if (*o == '*')
    o++;
  std::string name = o;
  /* A block in a block belongs to the function of the outer block.  */
  size_t pos = name.rfind ("_block_invoke");
  if (!name.compare (0, 2, "__") && pos != std::string::npos)
    name = name.substr (2, pos - 2);
  int n = ++counters[name];
  result = "__" + name + "_block_invoke";
  if (n != 1)
    result += "_" + std::to_string (n);
  return true;
}

/* Finish RECORD with the fields FIELDS.  If UNTYPED, the record is a block
   literal or a byref structure.  The Blocks runtime and the program also
   access these through struct Block_layout and struct Block_byref, which
   are declared in the program, so type based alias analysis must not tell
   the accesses apart.  Clang does not emit type based alias information
   for them either.  A typeless record has alias set 0, and an access to
   a nonaddressable field has the alias set of its record.  Both flags
   are streamed, so this also holds with -flto.  */

static void
finish_record (tree record, const char *name, tree fields,
	       bool untyped = false)
{
  for (tree f = fields; f; f = DECL_CHAIN (f))
    {
      DECL_CONTEXT (f) = record;
      if (untyped)
	DECL_NONADDRESSABLE_P (f) = 1;
    }
  if (untyped)
    TYPE_TYPELESS_STORAGE (record) = 1;
  TYPE_FIELDS (record) = fields;
  TYPE_NAME (record) = build_decl (UNKNOWN_LOCATION, TYPE_DECL,
				   get_identifier (name), record);
  TYPE_ARTIFICIAL (record) = 1;
  layout_type (record);
}

/* The common header of every block literal.  */

static tree
header_type (tree *invoke_field)
{
  tree head = NULL_TREE, last = NULL_TREE;
  tree rec = make_node (RECORD_TYPE);
  chain_field (&head, &last, make_field ("isa", ptr_type_node));
  chain_field (&head, &last, make_field ("flags", integer_type_node));
  chain_field (&head, &last, make_field ("reserved", integer_type_node));
  *invoke_field = chain_field (&head, &last,
			       make_field ("invoke", ptr_type_node));
  chain_field (&head, &last, make_field ("descriptor", ptr_type_node));
  finish_record (rec, "__block_literal_generic", head, true);
  return rec;
}

static tree
extern_decl (const char *name, tree type)
{
  tree d = build_decl (UNKNOWN_LOCATION, VAR_DECL, get_identifier (name),
		       type);
  TREE_PUBLIC (d) = 1;
  DECL_EXTERNAL (d) = 1;
  DECL_ARTIFICIAL (d) = 1;
  TREE_USED (d) = 1;
  return d;
}

static tree
runtime_class_decl (tree *cache, const char *name)
{
  if (!*cache)
    *cache = extern_decl (name,
			  build_array_type (ptr_type_node,
					    build_index_type (size_int (31))));
  return *cache;
}

static tree
runtime_call (tree *cache, const char *name, tree dst, tree src, int flags)
{
  if (!*cache)
    {
      tree d = build_fn_decl (name, dst
			      ? build_function_type_list (void_type_node,
							  ptr_type_node,
							  const_ptr_type_node,
							  integer_type_node,
							  NULL_TREE)
			      : build_function_type_list (void_type_node,
							  const_ptr_type_node,
							  integer_type_node,
							  NULL_TREE));
      DECL_ARTIFICIAL (d) = 1;
      if (c_block_cxx_decl_hook)
	c_block_cxx_decl_hook (d);
      *cache = d;
    }
  tree fl = build_int_cst (integer_type_node, flags);
  if (dst)
    return build_call_expr (*cache, 3, dst, src, fl);
  return build_call_expr (*cache, 2, src, fl);
}

/* Create the declaration of a static, artificial function ARGTYPES ->
   RETTYPE, with the parameters of ARGTYPES in *PARMS.  ARGTYPES is a
   TREE_LIST of types.  A variadic function has no void at the end.  */

static tree
make_function_decl (const char *prefix, int id, tree rettype, tree argtypes,
		    tree *parms_out)
{
  /* The name of an invoke function is not limited in length.  */
  std::string name = prefix;
  if (id >= 0)
    name += "_" + std::to_string (id);
  tree ftype = build_function_type (rettype, argtypes);
  tree fn = build_decl (UNKNOWN_LOCATION, FUNCTION_DECL,
			get_identifier (name.c_str ()), ftype);
  TREE_STATIC (fn) = 1;
  TREE_USED (fn) = 1;
  DECL_ARTIFICIAL (fn) = 1;
  DECL_IGNORED_P (fn) = 1;
  if (c_block_cxx_decl_hook)
    c_block_cxx_decl_hook (fn);
  tree parms = NULL_TREE, last = NULL_TREE;
  for (tree a = argtypes; a && TREE_VALUE (a) != void_type_node;
       a = TREE_CHAIN (a))
    {
      tree p = build_decl (UNKNOWN_LOCATION, PARM_DECL, NULL_TREE,
			   TREE_VALUE (a));
      DECL_ARG_TYPE (p) = TREE_VALUE (a);
      DECL_ARTIFICIAL (p) = 1;
      DECL_CONTEXT (p) = fn;
      /* Classes with a non-trivial copy constructor or destructor are
	 passed by invisible reference, and the caller owns the object.
	 The C++ front end does this in cp_genericize, which does not see
	 this function.  */
      if (TREE_ADDRESSABLE (TREE_VALUE (a)))
	{
	  TREE_TYPE (p) = build_reference_type (TREE_VALUE (a));
	  DECL_ARG_TYPE (p) = TREE_TYPE (p);
	  DECL_BY_REFERENCE (p) = 1;
	  TREE_ADDRESSABLE (p) = 0;
	  relayout_decl (p);
	}
      chain_field (&parms, &last, p);
    }
  DECL_ARGUMENTS (fn) = parms;
  *parms_out = parms;
  return fn;
}

/* Create a static, artificial function ARGTYPES -> RETTYPE and let
   BODY_FN make its body from the parameters and the result declaration.
   ARGTYPES is a TREE_LIST of types.  */

tree
c_block_make_function (const char *prefix, int id, tree rettype,
		       tree argtypes,
		       tree (*body_fn) (void *, tree, tree), void *data)
{
  tree parms;
  tree fn = make_function_decl (prefix, id, rettype,
				chainon (argtypes, void_list_node), &parms);
  DECL_INITIAL (fn) = make_node (BLOCK);
  tree res = build_decl (UNKNOWN_LOCATION, RESULT_DECL, NULL_TREE, rettype);
  DECL_ARTIFICIAL (res) = 1;
  DECL_IGNORED_P (res) = 1;
  DECL_CONTEXT (res) = fn;
  DECL_RESULT (fn) = res;
  push_struct_function (fn);
  tree body = body_fn (data, parms, res);
  DECL_SAVED_TREE (fn) = body;
  pop_cfun ();
  cgraph_node::finalize_function (fn, true);
  return fn;
}

/* Create the variadic function ARGTYPES, ... -> RETTYPE that adds DELTA
   bytes to its first argument and jumps to TARGET with all the other
   arguments unchanged.  A function that forwards its arguments cannot
   forward the arguments of the "...".  Return NULL_TREE if the target
   cannot make such a function.  */

tree
c_block_make_variadic_thunk (const char *prefix, int id, tree rettype,
			     tree argtypes, tree target, HOST_WIDE_INT delta)
{
  tree parms;
  tree fn = make_function_decl (prefix, id, rettype, argtypes, &parms);
  if (!targetm.asm_out.can_output_mi_thunk (fn, delta, 0, target))
    return NULL_TREE;
  /* The thunk is output as assembler code, and the target function must
     not be removed.  */
  TREE_ASM_WRITTEN (fn) = 1;
  TREE_ADDRESSABLE (target) = 1;
  cgraph_node *tnode = cgraph_node::get_create (target);
  tnode->create_thunk (fn, target, true, delta, 0, 0, NULL_TREE, target);
  return fn;
}

struct helper_data
{
  void *data;
  tree (*body_fn) (void *, tree, tree);
};

static tree
helper_body (void *d, tree parms, tree res)
{
  (void) res;
  helper_data *h = (helper_data *) d;
  return h->body_fn (h->data, parms, DECL_CHAIN (parms));
}

/* Create a static helper function of type void (PTYPE, ...) with NPARMS
   parameters of type PTYPE.  */

static tree
make_helper (const char *prefix, int id, int nparms, tree ptype,
	     tree (*body_fn) (void *, tree, tree), void *data)
{
  tree args = tree_cons (NULL_TREE, ptype, NULL_TREE);
  if (nparms == 2)
    args = tree_cons (NULL_TREE, ptype, args);
  helper_data h = { data, body_fn };
  return c_block_make_function (prefix, id, void_type_node, args,
				helper_body, &h);
}

/* Statements that call the runtime for the captured fields.  With P2 set,
   copy (DST = P1, SRC = P2), otherwise dispose of the fields of P1.  */

static tree
literal_helper_body (void *data, tree p1, tree p2)
{
  c_block_ctx *b = (c_block_ctx *) data;
  tree list = alloc_stmt_list ();
  for (unsigned i = 0; i < b->caps.length (); i++)
    {
      c_block_capture &c = b->caps[i];
      if (!c.helper)
	continue;
      int fl = c.flags ? c.flags : BLOCK_FIELD_IS_BLOCK;
      tree sf = build3 (COMPONENT_REF, TREE_TYPE (c.field),
			build_fold_indirect_ref (p2 ? p2 : p1), c.field,
			NULL_TREE);
      tree stmt;
      if (p2)
	{
	  tree df = build3 (COMPONENT_REF, TREE_TYPE (c.field),
			    build_fold_indirect_ref (p1), c.field, NULL_TREE);
	  stmt = runtime_call (&runtime_assign_fn, "_Block_object_assign",
			       build_fold_addr_expr (df),
			       fold_convert (const_ptr_type_node, sf), fl);
	}
      else
	stmt = runtime_call (&runtime_dispose_fn, "_Block_object_dispose",
			     NULL_TREE, fold_convert (const_ptr_type_node, sf),
			     fl);
      append_to_statement_list (stmt, &list);
    }
  return list;
}

static tree
byref_helper_body (void *data, tree p1, tree p2)
{
  tree rec = TREE_TYPE (TREE_TYPE (p1));
  tree value = NULL_TREE;
  for (tree f = TYPE_FIELDS (rec); f; f = DECL_CHAIN (f))
    value = f;
  int fl = c_block_field_flags (TREE_TYPE (value));
  fl = (fl ? fl : BLOCK_FIELD_IS_BLOCK) | BLOCK_BYREF_CALLER;
  (void) data;
  tree sv = build3 (COMPONENT_REF, TREE_TYPE (value),
		    build_fold_indirect_ref (p2 ? p2 : p1), value, NULL_TREE);
  if (p2)
    {
      tree dv = build3 (COMPONENT_REF, TREE_TYPE (value),
			build_fold_indirect_ref (p1), value, NULL_TREE);
      return runtime_call (&runtime_assign_fn, "_Block_object_assign",
			   build_fold_addr_expr (dv),
			   fold_convert (const_ptr_type_node, sv), fl);
    }
  return runtime_call (&runtime_dispose_fn, "_Block_object_dispose", NULL_TREE,
		       fold_convert (const_ptr_type_node, sv), fl);
}

/* A call of _Block_object_assign (*DST, SRC, FLAGS), where DST is the
   address of the slot, or of _Block_object_dispose (SRC, FLAGS) for
   a null DST.  */

tree
c_block_runtime_call (tree dst, tree src, int flags)
{
  if (dst)
    return runtime_call (&runtime_assign_fn, "_Block_object_assign", dst,
			 fold_convert (const_ptr_type_node, src), flags);
  return runtime_call (&runtime_dispose_fn, "_Block_object_dispose", NULL_TREE,
		       fold_convert (const_ptr_type_node, src), flags);
}

/* Return true if TYPE is the byref structure of a __block variable.  */

bool
c_block_byref_record_p (const_tree type)
{
  return (type && TREE_CODE (type) == RECORD_TYPE && TYPE_NAME (type)
	  && TREE_CODE (TYPE_NAME (type)) == TYPE_DECL
	  && DECL_NAME (TYPE_NAME (type))
	  && !strcmp (IDENTIFIER_POINTER (DECL_NAME (TYPE_NAME (type))),
		      "__block_byref"));
}

/* The name of the tag of the record or union TYPE for the type
   encoding, or "?" if it has none.  */

static const char *
encode_tag_name (tree type)
{
  type = TYPE_MAIN_VARIANT (type);
  tree name = TYPE_NAME (type);
  if (name && TREE_CODE (name) == TYPE_DECL)
    name = DECL_NAME (name);
  if (!name || TREE_CODE (name) != IDENTIFIER_NODE || IDENTIFIER_ANON_P (name))
    return "?";
  if (c_dialect_cxx () && TYPE_NAME (type)
      && TREE_CODE (TYPE_NAME (type)) == TYPE_DECL)
    {
      /* Clang spells the arguments of a template, but not the scope.  */
      const char *pretty
	= lang_hooks.decl_printable_name (TYPE_NAME (type), 2);
      const char *lt = strchr (pretty, '<');
      const char *p = pretty;
      for (const char *q = strstr (pretty, "::"); q && (!lt || q < lt);
	   q = strstr (q + 2, "::"))
	p = q + 2;
      return p;
    }
  return IDENTIFIER_POINTER (name);
}

static bool encode_type (tree, std::string &, bool);

/* Append the encodings of the members of the record or union TYPE.  The
   members of base classes are spelled out in place, as in Clang.  */

static bool
encode_fields (tree type, std::string &str)
{
  for (tree f = TYPE_FIELDS (type); f; f = DECL_CHAIN (f))
    {
      if (TREE_CODE (f) != FIELD_DECL)
	continue;
      tree ft = TREE_TYPE (f);
      if (DECL_BIT_FIELD (f))
	str += 'b' + std::to_string (tree_to_uhwi (DECL_SIZE (f)));
      else if (c_block_cxx_base_field_p && c_block_cxx_base_field_p (f))
	{
	  if (!encode_fields (ft, str))
	    return false;
	}
      else if (!encode_type (ft, str, TREE_CODE (ft) != POINTER_TYPE
				      && TREE_CODE (ft) != REFERENCE_TYPE))
	return false;
    }
  return true;
}

/* Append the Objective-C type encoding of TYPE to STR as Clang encodes
   the types of a block.  EXPAND is true where Clang spells out the members
   of a structure: for the structure itself and for a pointer to it that
   is the type of a parameter or the result, but not for a pointer inside
   another type.  Return false for a type that is not handled.  */

static bool
encode_type (tree type, std::string &str, bool expand)
{
  switch (TREE_CODE (type))
    {
    case VOID_TYPE:
      str += 'v';
      return true;
    case BOOLEAN_TYPE:
      str += 'B';
      return true;
    case ENUMERAL_TYPE:
    case INTEGER_TYPE:
      {
	bool u = TYPE_UNSIGNED (type);
	unsigned prec = TYPE_PRECISION (type);
	/* Clang gives an enumeration whose values fit into int the type
	   int, GCC makes it unsigned if there are no negative values.  */
	if (TREE_CODE (type) == ENUMERAL_TYPE && u
	    && !(c_block_cxx_fixed_enum_p && c_block_cxx_fixed_enum_p (type))
	    && prec == TYPE_PRECISION (integer_type_node))
	  {
	    bool fits = true;
	    for (tree v = TYPE_VALUES (type); v; v = TREE_CHAIN (v))
	      {
		tree c = TREE_VALUE (v);
		if (TREE_CODE (c) == CONST_DECL)
		  c = DECL_INITIAL (c);
		if (!c || !tree_fits_uhwi_p (c)
		    || tree_to_uhwi (c) > 0x7fffffff)
		  fits = false;
	      }
	    if (fits)
	      u = false;
	  }
	char c;
	if (prec == TYPE_PRECISION (char_type_node))
	  c = u ? 'C' : 'c';
	else if (prec == TYPE_PRECISION (short_integer_type_node))
	  c = u ? 'S' : 's';
	else if (TYPE_MAIN_VARIANT (type) == long_integer_type_node
		 || TYPE_MAIN_VARIANT (type) == long_unsigned_type_node)
	  /* Clang tells a 32-bit long from an int.  */
	  c = prec == 32 ? (u ? 'L' : 'l') : (u ? 'Q' : 'q');
	else if (prec == TYPE_PRECISION (integer_type_node))
	  c = u ? 'I' : 'i';
	else if (prec == 64)
	  c = u ? 'Q' : 'q';
	else if (prec == 128)
	  c = u ? 'T' : 't';
	else
	  return false;
	str += c;
	return true;
      }
    case REAL_TYPE:
      if (TYPE_PRECISION (type) == TYPE_PRECISION (float_type_node))
	str += 'f';
      else if (TYPE_MAIN_VARIANT (type) == long_double_type_node)
	str += 'D';
      else if (TYPE_PRECISION (type) == TYPE_PRECISION (double_type_node))
	str += 'd';
      else
	return false;
      return true;
    case COMPLEX_TYPE:
      str += 'j';
      return encode_type (TREE_TYPE (type), str, false);
    case VECTOR_TYPE:
    case OFFSET_TYPE:
      /* Clang has no encoding for vectors and data member pointers.  */
      return true;
    case NULLPTR_TYPE:
      str += '*';
      return true;
    case FUNCTION_TYPE:
    case METHOD_TYPE:
      str += '?';
      return true;
    case ARRAY_TYPE:
      {
	tree dom = TYPE_DOMAIN (type);
	tree max = dom ? TYPE_MAX_VALUE (dom) : NULL_TREE;
	HOST_WIDE_INT n = 0;
	if (max && tree_fits_shwi_p (max))
	  n = tree_to_shwi (max) + 1;
	str += '[' + std::to_string (n);
	if (!encode_type (TREE_TYPE (type), str,
			  TREE_CODE (TREE_TYPE (type)) != POINTER_TYPE))
	  return false;
	str += ']';
	return true;
      }
    case RECORD_TYPE:
    case UNION_TYPE:
      {
	bool rec = TREE_CODE (type) == RECORD_TYPE;
	/* A pointer to a member function has no encoding.  */
	if (rec && TYPE_FIELDS (type) && DECL_NAME (TYPE_FIELDS (type))
	    && !strcmp (IDENTIFIER_POINTER (DECL_NAME (TYPE_FIELDS (type))),
			"__pfn"))
	  return true;
	str += rec ? '{' : '(';
	str += encode_tag_name (type);
	if (expand)
	  {
	    str += '=';
	    if (!encode_fields (type, str))
	      return false;
	  }
	str += rec ? '}' : ')';
	return true;
      }
    case POINTER_TYPE:
    case REFERENCE_TYPE:
      {
	if (TREE_CODE (type) == POINTER_TYPE && c_block_pointer_type_p (type))
	  {
	    str += "@?";
	    if (TARGET_MACHO && expand)
	      {
		/* Clang spells the signature of a block pointer on Darwin:
		   "@?<" result "@?" parameters ">".  */
		tree ft = TREE_TYPE (type);
		str += '<';
		if (!encode_type (TREE_TYPE (ft), str, true))
		  return false;
		str += "@?";
		for (tree a = TYPE_ARG_TYPES (ft);
		     a && TREE_VALUE (a) != void_type_node;
		     a = TREE_CHAIN (a))
		  if (!encode_type (TREE_VALUE (a), str, true))
		    return false;
		str += '>';
	      }
	    return true;
	  }
	if (c_dialect_objc () && TREE_CODE (type) == POINTER_TYPE)
	  if (char *objc = objc_block_encode_type (type, expand))
	    {
	      str += objc;
	      free (objc);
	      return true;
	    }
	tree t = TREE_TYPE (type);
	tree m = TYPE_MAIN_VARIANT (t);
	if (m == char_type_node || m == signed_char_type_node
	    || m == unsigned_char_type_node)
	  {
	    str += '*';
	    return true;
	  }
	str += '^';
	if (TREE_CODE (m) == FUNCTION_TYPE)
	  {
	    str += '?';
	    return true;
	  }
	bool rec = RECORD_OR_UNION_TYPE_P (m);
	if (rec && expand)
	  return encode_type (m, str, true);
	if (rec)
	  {
	    str += (TREE_CODE (m) == RECORD_TYPE ? '{' : '(');
	    str += encode_tag_name (m);
	    str += (TREE_CODE (m) == RECORD_TYPE ? '}' : ')');
	    return true;
	  }
	return encode_type (m, str, false);
      }
    default:
      return false;
    }
}

/* Append the encoding of the parameter or result type TYPE.  */

static bool
encode_top_type (tree type, std::string &str)
{
  if (TREE_CODE (type) == POINTER_TYPE && TYPE_READONLY (type)
      && !c_block_pointer_type_p (type)
      && !(c_dialect_objc () && objc_is_object_ptr (type)))
    str += 'r';
  return encode_type (type, str, true);
}

/* The size Clang assigns to a parameter: integral types at least as
   large as int, arrays as pointers.  */

static HOST_WIDE_INT
encode_size (tree type)
{
  HOST_WIDE_INT sz = int_size_in_bytes (type);
  if (sz > 0 && INTEGRAL_TYPE_P (type))
    sz = MAX (sz, int_size_in_bytes (integer_type_node));
  else if (TREE_CODE (type) == ARRAY_TYPE)
    sz = GET_MODE_SIZE (ptr_mode);
  return sz;
}

/* The signature string of a block with the function type FNTYPE, as
   Clang encodes it: the return type, the size of the arguments and then
   each argument with its offset, the block itself being "@?0".  A function
   type has no qualifiers on the return type and, in C++, on the parameter
   types, but Clang encodes the const of a pointer that is a typedef name:
   RET_QUALS are the qualifiers of the return type, and PARMS, if not
   NULL_TREE, the parameters, whose qualified types are used for these.
   Return NULL_TREE if a type is not handled.  */

tree
c_block_signature (tree fntype, tree parms, int ret_quals)
{
  std::string ret, args;
  tree rt = TREE_TYPE (fntype);
  if (ret_quals)
    rt = build_qualified_type (rt, ret_quals | TYPE_QUALS (rt));
  if (!encode_top_type (rt, ret))
    return NULL_TREE;
  unsigned HOST_WIDE_INT off = GET_MODE_SIZE (ptr_mode);
  args = "@?0";
  auto_vec<tree> types;
  for (tree a = TYPE_ARG_TYPES (fntype); a && TREE_VALUE (a) != void_type_node;
       a = TREE_CHAIN (a))
    {
      tree t = TREE_VALUE (a);
      /* Clang encodes the const of a pointer for a typedef name only, and
	 a typedef name has a TYPE_NAME.  The types of other parameters,
	 such as a class passed by invisible reference, are those of the
	 function type.  */
      if (parms
	  && TREE_CODE (t) == POINTER_TYPE
	  && TYPE_MAIN_VARIANT (TREE_TYPE (parms)) == TYPE_MAIN_VARIANT (t)
	  && TYPE_NAME (TREE_TYPE (parms)))
	t = TREE_TYPE (parms);
      if (parms)
	parms = DECL_CHAIN (parms);
      types.safe_push (t);
    }
  for (tree t : types)
    {
      HOST_WIDE_INT sz = encode_size (t);
      if (sz < 0 || !encode_top_type (t, args))
	return NULL_TREE;
      args += std::to_string (off);
      off += sz;
    }
  std::string all = ret + std::to_string (off) + args;
  return build_string_literal (all.size () + 1, all.c_str ());
}

/* The extended layout of a block literal or of the value of a __block
   variable tells a debugger or a leak checker which words hold objects.
   It is a list of runs of words that are not objects, strong objects
   (blocks and, in Objective-C, object pointers), byref structures and
   unretained objects.  */

enum layout_kind
{
  LAYOUT_NONE = 0,
  LAYOUT_NON_OBJECT_BYTES = 1,
  LAYOUT_NON_OBJECT_WORDS = 2,
  LAYOUT_STRONG = 3,
  LAYOUT_BYREF = 4,
  LAYOUT_UNRETAINED = 6
};

struct layout_run
{
  int kind;
  unsigned HOST_WIDE_INT bytes;
};

struct layout_builder
{
  /* The runs, in address order, and the offset behind the last one.  */
  std::vector<layout_run> runs;
  unsigned HOST_WIDE_INT pos;
  /* The kind of an object pointer.  */
  int object_kind;
  /* Byref structures are only referred to by a block literal.  */
  bool byref_ok;
};

/* Record that the bytes from OFF to OFF + SIZE have the kind KIND.  The
   padding in front of them belongs to the run before them, as in Clang's
   layout: a run of objects reaches up to the next member, however far
   that is.  Only the last run keeps its own size.  Nothing in front of the
   first run is recorded.  A run of size 0 separates the runs that are next
   to it.  */

static void
layout_add (layout_builder &lb, int kind, unsigned HOST_WIDE_INT off,
	    unsigned HOST_WIDE_INT size)
{
  if (off > lb.pos)
    {
      if (!lb.runs.empty ())
	lb.runs.back ().bytes += off - lb.pos;
      lb.pos = off;
    }
  if (!lb.runs.empty () && lb.runs.back ().kind == kind && off >= lb.pos)
    lb.runs.back ().bytes += size;
  else
    lb.runs.push_back ({ kind, size });
  lb.pos = off + size;
}

/* True if the member F of a class does not take part in the layout.  Clang
   looks at the declared data members only: not at the table pointer or the
   base classes, and not at the padding members that the C++ front end puts
   into the closure object of a block literal to keep Clang's layout of the
   captures.  */

static bool
layout_skipped_field_p (tree f)
{
  if (!DECL_ARTIFICIAL (f))
    return false;
  if (!DECL_NAME (f))
    return true;
  const char *name = IDENTIFIER_POINTER (DECL_NAME (f));
  return startswith (name, "__pad") || startswith (name, "_vptr");
}

/* The innermost element type of the array type TYPE, or TYPE.  */

static tree
layout_base_type (tree type)
{
  while (TREE_CODE (type) == ARRAY_TYPE)
    type = TREE_TYPE (type);
  return type;
}

static void layout_walk (layout_builder &, tree, unsigned HOST_WIDE_INT);

/* Add the member of type TYPE at offset OFF of a structure or union.
   Clang gives the objects inside a nested structure or union the kind of
   an ordinary capture, not the kind of the structure that contains it.  */

static void
layout_walk_member (layout_builder &lb, tree type, unsigned HOST_WIDE_INT off)
{
  int kind = lb.object_kind;
  tree base = layout_base_type (type);
  if (base && (TREE_CODE (base) == RECORD_TYPE
	       || TREE_CODE (base) == UNION_TYPE))
    lb.object_kind = LAYOUT_STRONG;
  layout_walk (lb, type, off);
  lb.object_kind = kind;
}

/* Add the members of an object of type TYPE at offset OFF: object
   pointers with their own kind, everything else as bytes that are not
   objects.  */

static void
layout_walk (layout_builder &lb, tree type, unsigned HOST_WIDE_INT off)
{
  if (!type || type == error_mark_node)
    return;
  HOST_WIDE_INT size = int_size_in_bytes (type);
  if (size == 0 && TREE_CODE (type) == ARRAY_TYPE && off >= lb.pos)
    {
      /* An array without elements is a run of size 0.  It keeps the runs
	 next to it apart, except where its elements are objects.  */
      tree base = layout_base_type (type);
      bool objects = (TREE_CODE (base) == POINTER_TYPE
		      && c_block_field_flags (base));
      layout_add (lb, objects ? lb.object_kind : LAYOUT_NONE, off, 0);
      return;
    }
  if (size <= 0)
    return;
  if (off < lb.pos)
    return;
  switch (TREE_CODE (type))
    {
    case POINTER_TYPE:
    case REFERENCE_TYPE:
      if (lb.byref_ok && c_block_byref_record_p (TREE_TYPE (type)))
	layout_add (lb, LAYOUT_BYREF, off, size);
      else if (TREE_CODE (type) == POINTER_TYPE
	       && c_block_field_flags (type))
	layout_add (lb, lb.object_kind, off, size);
      else
	layout_add (lb, LAYOUT_NONE, off, size);
      break;
    case RECORD_TYPE:
      if (c_block_byref_record_p (type))
	{
	  layout_add (lb, LAYOUT_NONE, off, size);
	  break;
	}
      {
	/* Clang skips the bit-fields and the members without a name, such
	   as an anonymous union, unless one of them is the last member.  */
	tree skipped = NULL_TREE;
	for (tree f = TYPE_FIELDS (type); f; f = DECL_CHAIN (f))
	  {
	    if (TREE_CODE (f) != FIELD_DECL || layout_skipped_field_p (f)
		|| !tree_fits_uhwi_p (byte_position (f)))
	      continue;
	    if (DECL_BIT_FIELD (f) || !DECL_NAME (f))
	      {
		skipped = f;
		continue;
	      }
	    skipped = NULL_TREE;
	    layout_walk_member (lb, TREE_TYPE (f),
				off + tree_to_uhwi (byte_position (f)));
	  }
	if (skipped)
	  {
	    unsigned HOST_WIDE_INT foff, fsize;
	    if (DECL_BIT_FIELD (skipped))
	      {
		if (!tree_fits_uhwi_p (DECL_SIZE (skipped)))
		  break;
		foff = off + int_bit_position (skipped) / BITS_PER_UNIT;
		fsize = (tree_to_uhwi (DECL_SIZE (skipped)) + BITS_PER_UNIT - 1)
			/ BITS_PER_UNIT;
	      }
	    else
	      {
		foff = off + tree_to_uhwi (byte_position (skipped));
		fsize = int_size_in_bytes (TREE_TYPE (skipped));
	      }
	    if (foff >= lb.pos && fsize > 0)
	      layout_add (lb, LAYOUT_NONE, foff, fsize);
	  }
      }
      break;
    case UNION_TYPE:
      /* Only the first of the largest members counts.  */
      {
	tree big = NULL_TREE;
	HOST_WIDE_INT big_size = 0;
	for (tree f = TYPE_FIELDS (type); f; f = DECL_CHAIN (f))
	  if (TREE_CODE (f) == FIELD_DECL && !DECL_BIT_FIELD (f)
	      && int_size_in_bytes (TREE_TYPE (f)) > big_size)
	    {
	      big = f;
	      big_size = int_size_in_bytes (TREE_TYPE (f));
	    }
	if (big && tree_fits_uhwi_p (byte_position (big)))
	  layout_walk_member (lb, TREE_TYPE (big),
			      off + tree_to_uhwi (byte_position (big)));
	else
	  layout_add (lb, LAYOUT_NONE, off, size);
      }
      break;
    case ARRAY_TYPE:
      {
	tree et = TREE_TYPE (type);
	HOST_WIDE_INT esize = int_size_in_bytes (et);
	if (esize > 0
	    && (TREE_CODE (et) == ARRAY_TYPE || TREE_CODE (et) == RECORD_TYPE
		|| TREE_CODE (et) == UNION_TYPE
		|| TREE_CODE (et) == POINTER_TYPE
		|| TREE_CODE (et) == REFERENCE_TYPE))
	  for (HOST_WIDE_INT i = 0; i < size / esize && i < 4096; i++)
	    layout_walk (lb, et, off + i * esize);
	else
	  layout_add (lb, LAYOUT_NONE, off, size);
      }
      break;
    default:
      layout_add (lb, LAYOUT_NONE, off, size);
      break;
    }
}

/* Encode the runs as the layout value, an integer for runs of the form
   strong, byref and weak objects only, a pointer to a string of run
   descriptors otherwise.  Like Clang, split a run that is not a multiple
   of a word and drop the runs of non-object bytes at the end.  */

static tree
layout_value (layout_builder &lb)
{
  unsigned HOST_WIDE_INT word = GET_MODE_SIZE (ptr_mode);
  std::string str;
  for (const layout_run &r : lb.runs)
    {
      int kind = r.kind;
      unsigned HOST_WIDE_INT n = r.bytes, residue = 0;
      if (kind == LAYOUT_NONE)
	{
	  residue = n % word;
	  n -= residue;
	  kind = LAYOUT_NON_OBJECT_WORDS;
	}
      n /= word;
      for (; n >= 16; n -= 16)
	str += (char) ((kind << 4) | 15);
      if (n)
	str += (char) ((kind << 4) | (n - 1));
      if (residue)
	str += (char) ((LAYOUT_NON_OBJECT_BYTES << 4) | (residue - 1));
    }
  while (!str.empty ()
	 && ((unsigned char) str.back () >> 4 == LAYOUT_NON_OBJECT_BYTES
	     || (unsigned char) str.back () >> 4 == LAYOUT_NON_OBJECT_WORDS))
    str.pop_back ();
  /* A layout of at most one run each of strong, byref and weak objects, in
     this order, with less than 16 words in each, is the value itself: one
     nibble for each of them.  */
  if (!str.empty () && str.size () <= 3)
    {
      unsigned HOST_WIDE_INT value = 0;
      int last = 0;
      for (char c : str)
	{
	  int kind = (unsigned char) c >> 4, n = ((unsigned char) c & 15) + 1;
	  if (kind < LAYOUT_STRONG || kind > LAYOUT_STRONG + 2 || kind <= last
	      || n == 16)
	    {
	      value = 0;
	      break;
	    }
	  last = kind;
	  value |= (unsigned HOST_WIDE_INT) n << (4 * (LAYOUT_STRONG + 2 - kind));
	}
      if (value)
	return fold_convert (ptr_type_node, size_int (value));
    }
  return fold_convert (ptr_type_node,
		       build_string_literal (str.size () + 1, str.c_str ()));
}

/* The extended layout of the block literal REC, whose captured variables
   follow the five members of the header.  */

tree
c_block_extended_layout (tree rec)
{
  layout_builder lb;
  tree f = TYPE_FIELDS (rec);
  tree last = f;
  for (int i = 0; i < 5; i++)
    {
      last = f;
      f = DECL_CHAIN (f);
    }
  lb.pos = (tree_to_uhwi (byte_position (last))
	    + int_size_in_bytes (TREE_TYPE (last)));
  lb.object_kind = LAYOUT_STRONG;
  lb.byref_ok = true;
  /* The padding in front of the first capture is a run of its own.  The
     captures that Clang puts into the gap behind the header make it
     smaller.  In C++ the captures are the members of the closure
     object.  */
  if (f)
    {
      unsigned HOST_WIDE_INT start = tree_to_uhwi (byte_position (f));
      if (DECL_NAME (f)
	  && !strcmp (IDENTIFIER_POINTER (DECL_NAME (f)), "closure"))
	{
	  tree first = TYPE_FIELDS (TREE_TYPE (f));
	  while (first && (TREE_CODE (first) != FIELD_DECL
			   || layout_skipped_field_p (first)))
	    first = DECL_CHAIN (first);
	  if (first)
	    start += tree_to_uhwi (byte_position (first));
	}
      if (start > lb.pos)
	layout_add (lb, LAYOUT_NONE, lb.pos, start - lb.pos);
    }
  for (; f; f = DECL_CHAIN (f))
    layout_walk (lb, TREE_TYPE (f), tree_to_uhwi (byte_position (f)));
  return layout_value (lb);
}

/* Build the static descriptor of a block literal of type REC.  COPY and
   DISPOSE are the helper functions or NULL_TREE.  */

tree
c_block_build_descriptor (tree rec, int id, tree copy, tree dispose,
			  tree signature, tree layout)
{
  tree dhead = NULL_TREE, dlast = NULL_TREE;
  tree drec = make_node (RECORD_TYPE);
  chain_field (&dhead, &dlast, make_field ("reserved",
					   long_unsigned_type_node));
  chain_field (&dhead, &dlast, make_field ("size", long_unsigned_type_node));
  if (copy)
    {
      chain_field (&dhead, &dlast, make_field ("copy", ptr_type_node));
      chain_field (&dhead, &dlast, make_field ("dispose", ptr_type_node));
    }
  if (signature)
    {
      chain_field (&dhead, &dlast, make_field ("signature", ptr_type_node));
      chain_field (&dhead, &dlast, make_field ("layout", ptr_type_node));
    }
  finish_record (drec, "__block_descriptor", dhead);
  vec<constructor_elt, va_gc> *dv = NULL;
  tree f = TYPE_FIELDS (drec);
  CONSTRUCTOR_APPEND_ELT (dv, f, build_int_cst (long_unsigned_type_node, 0));
  f = DECL_CHAIN (f);
  /* Clang does not count the padding behind the last member.  */
  tree last = TYPE_FIELDS (rec);
  while (DECL_CHAIN (last))
    last = DECL_CHAIN (last);
  tree end = size_binop (PLUS_EXPR, byte_position (last),
			 DECL_SIZE_UNIT (last));
  /* In C++ the captured variables are the members of the closure object.  */
  if (DECL_NAME (last)
      && !strcmp (IDENTIFIER_POINTER (DECL_NAME (last)), "closure"))
    {
      tree clast = NULL_TREE;
      for (tree f = TYPE_FIELDS (TREE_TYPE (last)); f; f = DECL_CHAIN (f))
	if (TREE_CODE (f) == FIELD_DECL)
	  clast = f;
      if (clast)
	end = size_binop (PLUS_EXPR, byte_position (last),
			  size_binop (PLUS_EXPR, byte_position (clast),
				      DECL_SIZE_UNIT (clast)));
    }
  CONSTRUCTOR_APPEND_ELT (dv, f, fold_convert (long_unsigned_type_node, end));
  if (copy)
    {
      f = DECL_CHAIN (f);
      CONSTRUCTOR_APPEND_ELT (dv, f,
			      fold_convert (ptr_type_node,
					    build_fold_addr_expr (copy)));
      f = DECL_CHAIN (f);
      CONSTRUCTOR_APPEND_ELT (dv, f,
			      fold_convert (ptr_type_node,
					    build_fold_addr_expr (dispose)));
    }
  if (signature)
    {
      f = DECL_CHAIN (f);
      CONSTRUCTOR_APPEND_ELT (dv, f, fold_convert (ptr_type_node, signature));
      CONSTRUCTOR_APPEND_ELT (dv, DECL_CHAIN (f),
			      layout ? layout : null_pointer_node);
    }
  char name[48];
  snprintf (name, sizeof name, "__block_descriptor_%d", id);
  tree desc = build_decl (UNKNOWN_LOCATION, VAR_DECL, get_identifier (name),
			  drec);
  TREE_STATIC (desc) = 1;
  TREE_READONLY (desc) = 1;
  TREE_CONSTANT (desc) = 1;
  TREE_USED (desc) = 1;
  DECL_ARTIFICIAL (desc) = 1;
  DECL_IGNORED_P (desc) = 1;
  DECL_INITIAL (desc) = build_constructor (drec, dv);
  TREE_CONSTANT (DECL_INITIAL (desc)) = 1;
  TREE_STATIC (DECL_INITIAL (desc)) = 1;
  rest_of_decl_compilation (desc, 1, 0);
  return desc;
}

/* The constructor elements of the header of a block literal.  */

void
c_block_header_init (vec<constructor_elt, va_gc> **v, tree rec, bool global,
		     unsigned flags, tree invoke_fn, tree desc)
{
  tree isa = build_fold_addr_expr
    (global
     ? runtime_class_decl (&runtime_global_block, "_NSConcreteGlobalBlock")
     : runtime_class_decl (&runtime_stack_block, "_NSConcreteStackBlock"));
  TREE_USED (invoke_fn) = 1;
  tree f = TYPE_FIELDS (rec);
  CONSTRUCTOR_APPEND_ELT (*v, f, fold_convert (ptr_type_node, isa));
  f = DECL_CHAIN (f);
  CONSTRUCTOR_APPEND_ELT (*v, f, build_int_cst (integer_type_node,
						(int) (unsigned) flags));
  f = DECL_CHAIN (f);
  CONSTRUCTOR_APPEND_ELT (*v, f, build_int_cst (integer_type_node, 0));
  f = DECL_CHAIN (f);
  CONSTRUCTOR_APPEND_ELT (*v, f,
			  fold_convert (ptr_type_node,
					build_fold_addr_expr (invoke_fn)));
  f = DECL_CHAIN (f);
  CONSTRUCTOR_APPEND_ELT (*v, f,
			  fold_convert (ptr_type_node,
					build_fold_addr_expr (desc)));
}

/* A record for a block literal with the header and the fields FIELDS.  */

tree
c_block_literal_record (const char *name, tree fields)
{
  tree head = NULL_TREE, last = NULL_TREE;
  tree rec = make_node (RECORD_TYPE);
  chain_field (&head, &last, make_field ("__isa", ptr_type_node));
  chain_field (&head, &last, make_field ("__flags", integer_type_node));
  chain_field (&head, &last, make_field ("__reserved", integer_type_node));
  chain_field (&head, &last, make_field ("__FuncPtr", ptr_type_node));
  chain_field (&head, &last, make_field ("__descriptor", ptr_type_node));
  if (fields)
    chain_field (&head, &last, fields);
  finish_record (rec, name, head, true);
  return rec;
}

/* Start a block literal.  The caller parses the block body as the
   function C_BLOCK_SELF is the first parameter of.  */

c_block_ctx *
c_block_start (void)
{
  c_block_ctx *b = XCNEW (c_block_ctx);
  b->outer = c_cur_block;
  b->id = block_counter++;
  b->caps.create (0);
  b->record = make_node (RECORD_TYPE);
  chain_field (&b->fields, &b->last_field,
	       make_field ("__isa", ptr_type_node));
  chain_field (&b->fields, &b->last_field,
	       make_field ("__flags", integer_type_node));
  chain_field (&b->fields, &b->last_field,
	       make_field ("__reserved", integer_type_node));
  chain_field (&b->fields, &b->last_field,
	       make_field ("__FuncPtr", ptr_type_node));
  chain_field (&b->fields, &b->last_field,
	       make_field ("__descriptor", ptr_type_node));
  tree ptype = build_pointer_type (b->record);
  b->self = build_decl (UNKNOWN_LOCATION, PARM_DECL,
			get_identifier (".block_descriptor"), ptype);
  DECL_ARG_TYPE (b->self) = ptype;
  DECL_ARTIFICIAL (b->self) = 1;
  TREE_USED (b->self) = 1;
  c_cur_block = b;
  return b;
}

tree
c_block_self_parm (c_block_ctx *b)
{
  return b->self;
}

/* Return a copy of the attributes ATTRS for the invoke function of a block,
   which has the block as an additional first parameter: the parameter
   numbers of format and format_arg move by one.  If LITERAL_P, ATTRS are
   those of a block literal, and sentinel, which only matters for calls, is
   dropped.  */

tree
c_block_adjust_attributes (tree attrs, bool literal_p)
{
  tree res = NULL_TREE, *tail = &res;
  for (tree a = attrs; a; a = TREE_CHAIN (a))
    {
      tree name = get_attribute_name (a);
      if (literal_p && is_attribute_p ("sentinel", name))
	continue;
      tree args = TREE_VALUE (a);
      bool fmt = is_attribute_p ("format", name);
      if (fmt || is_attribute_p ("format_arg", name))
	{
	  args = copy_list (args);
	  /* format has the archetype first; the numbers follow.  */
	  for (tree t = fmt && args ? TREE_CHAIN (args) : args; t;
	       t = TREE_CHAIN (t))
	    if (TREE_CODE (TREE_VALUE (t)) == INTEGER_CST
		&& !integer_zerop (TREE_VALUE (t)))
	      TREE_VALUE (t)
		= build_int_cst (TREE_TYPE (TREE_VALUE (t)),
				 TREE_INT_CST_LOW (TREE_VALUE (t)) + 1);
	}
      *tail = tree_cons (TREE_PURPOSE (a), args, NULL_TREE);
      tail = &TREE_CHAIN (*tail);
    }
  return res;
}

void
c_block_set_fndecl (c_block_ctx *b, tree fn)
{
  b->fndecl = fn;
  DECL_CONTEXT (b->self) = fn;
}

/* Complete the layout of the block literal.  All captures are known when
   the body has been parsed.  */

/* The position of the capture C in the literal: Clang puts the variables
   with the largest alignment first and then objects, blocks and __block
   variables, each in the order of first use.  */

/* The alignment in bits of a captured variable of type TYPE in a block
   literal.  Clang aligns long long and double, and the complex types of
   them, to 8, and a vector to its size up to 16, whatever the ABI says for
   a structure member (32-bit ARM aligns them to 4).  A long double has
   the alignment of its type.  */

unsigned
c_block_capture_align (tree type)
{
  unsigned align = TYPE_ALIGN (type);
  tree elt = TREE_CODE (type) == COMPLEX_TYPE ? TREE_TYPE (type) : type;
  if ((INTEGRAL_TYPE_P (elt) || SCALAR_FLOAT_TYPE_P (elt))
      && TYPE_PRECISION (elt) == 64
      && TYPE_MAIN_VARIANT (elt) != long_double_type_node)
    align = MAX (align, 64);
  if (VECTOR_TYPE_P (type) && tree_fits_uhwi_p (TYPE_SIZE (type)))
    align = MAX (align, MIN (tree_to_uhwi (TYPE_SIZE (type)), 128));
  return align;
}

/* Give the field FIELD of a block literal the alignment of its type as
   c_block_capture_align says.  */

void
c_block_set_capture_align (tree field)
{
  SET_DECL_ALIGN (field, c_block_capture_align (TREE_TYPE (field)));
  DECL_USER_ALIGN (field) = 1;
}

static int
capture_rank (const c_block_capture &c)
{
  switch (c.flags)
    {
    case C_BLOCK_FIELD_IS_OBJECT:
      return 0;
    case C_BLOCK_FIELD_IS_BLOCK:
      return 1;
    case C_BLOCK_FIELD_IS_BYREF:
      return 2;
    default:
      return 3;
    }
}

static bool
capture_before_p (const c_block_order_item &a, const c_block_order_item &b)
{
  unsigned aa = DECL_ALIGN (a.field);
  unsigned ba = DECL_ALIGN (b.field);
  if (aa != ba)
    return aa > ba;
  return a.rank < b.rank;
}

/* Put the captured variables ITEMS in the order of the block literal:
   the variables with the largest alignment first, then by rank, otherwise
   in the order of first use.  The fields must have their alignment set by
   c_block_set_capture_align.  */

void
c_block_order_captures (vec<c_block_order_item> &items)
{
  for (unsigned i = 1; i < items.length (); i++)
    {
      c_block_order_item c = items[i];
      unsigned j = i;
      while (j > 0 && capture_before_p (c, items[j - 1]))
	{
	  items[j] = items[j - 1];
	  j--;
	}
      items[j] = c;
    }
  /* Where the header ends before an address that the first variable
     needs, the variables whose alignment the end of the header has move
     to the front, in their order, until the next address is one that the
     first variable can have.  */
  if (items.is_empty ())
    return;
  unsigned HOST_WIDE_INT pos = 3 * GET_MODE_SIZE (ptr_mode) + 8;
  unsigned HOST_WIDE_INT low = pos & -pos;
  unsigned HOST_WIDE_INT front = DECL_ALIGN_UNIT (items[0].field);
  unsigned n = 0;
  for (unsigned i = 1; front > low && pos % front && i < items.length ();
       i++)
    if (DECL_ALIGN_UNIT (items[i].field) <= low)
      {
	c_block_order_item c = items[i];
	for (unsigned k = i; k > n; k--)
	  items[k] = items[k - 1];
	items[n++] = c;
	pos = ROUND_UP (pos, DECL_ALIGN_UNIT (c.field))
	      + tree_to_uhwi (TYPE_SIZE_UNIT (TREE_TYPE (c.field)));
      }
}

void
c_block_layout (c_block_ctx *b)
{
  if (!TYPE_SIZE (b->record))
    {
      /* The header has five members; the captures follow in the order
	 of c_block_order_captures.  */
      for (unsigned i = 0; i < b->caps.length (); i++)
	c_block_set_capture_align (b->caps[i].field);
      if (b->caps.length () > 1)
	{
	  tree last = b->fields;
	  for (int i = 0; i < 4; i++)
	    last = DECL_CHAIN (last);
	  auto_vec<c_block_order_item> items;
	  for (unsigned i = 0; i < b->caps.length (); i++)
	    items.safe_push ({ b->caps[i].field, capture_rank (b->caps[i]) });
	  c_block_order_captures (items);
	  auto_vec<c_block_capture> sorted;
	  for (c_block_order_item &it : items)
	    for (unsigned i = 0; i < b->caps.length (); i++)
	      if (b->caps[i].field == it.field)
		sorted.safe_push (b->caps[i]);
	  for (unsigned i = 0; i < b->caps.length (); i++)
	    b->caps[i] = sorted[i];
	  for (unsigned i = 0; i < b->caps.length (); i++)
	    {
	      DECL_CHAIN (last) = b->caps[i].field;
	      last = b->caps[i].field;
	    }
	  DECL_CHAIN (last) = NULL_TREE;
	  b->last_field = last;
	}
      char name[40];
      snprintf (name, sizeof name, "__block_literal_%d", b->id);
      finish_record (b->record, name, b->fields, true);
    }
}

/* Set the return type of a block whose return type is not written.  */

void
c_block_set_return_type (c_block_ctx *b, tree type)
{
  b->ret_seen = true;
  tree fn = b->fndecl;
  tree ft = TREE_TYPE (fn);
  tree nt = build_function_type (type, TYPE_ARG_TYPES (ft));
  TREE_TYPE (fn) = nt;
  tree res = DECL_RESULT (fn);
  TREE_TYPE (res) = type;
  DECL_SIZE (res) = NULL_TREE;
  DECL_SIZE_UNIT (res) = NULL_TREE;
  layout_decl (res, 0);
}

static tree
self_ref (c_block_ctx *b)
{
  return build_fold_indirect_ref (b->self);
}

int
c_block_next_id (void)
{
  return block_counter++;
}

static tree byref_value_of (tree);

/* A variable that stands for D in the debug info only: it has the name of D
   and the type VTYPE, and its value is EXPR.  Nothing refers to it by name.
   Like the variables of the frame of a nested function, its location comes
   from the expression.  */

static tree
make_debug_decl (tree d, tree vtype, tree expr, tree fn)
{
  tree p = build_decl (DECL_SOURCE_LOCATION (d), VAR_DECL, DECL_NAME (d),
		       vtype);
  DECL_CONTEXT (p) = fn;
  TREE_USED (p) = 1;
  DECL_READ_P (p) = 1;
  suppress_warning (p);
  SET_DECL_VALUE_EXPR (p, expr);
  DECL_HAS_VALUE_EXPR_P (p) = 1;
  DECL_ATTRIBUTES (p) = tree_cons (get_identifier ("__block_debug"),
				   NULL_TREE, NULL_TREE);
  return p;
}

/* Return true if D was made by make_debug_decl.  It is in a scope but
   has no binding for the name.  */

bool
c_block_debug_decl_p (const_tree d)
{
  return (VAR_P (d) && DECL_ATTRIBUTES (d)
	  && lookup_attribute ("__block_debug", DECL_ATTRIBUTES (d)));
}

/* Return the field of B that holds the captured variable D.  */

static c_block_capture *
find_capture (c_block_ctx *b, tree d)
{
  for (unsigned i = 0; i < b->caps.length (); i++)
    if (b->caps[i].decl == d)
      return &b->caps[i];
  gcc_assert (!TYPE_SIZE (b->record));
  c_block_capture c;
  c.decl = d;
  c.byref = c_block_byref_decl_p (d);
  tree type = c.byref ? build_pointer_type (TREE_TYPE (d)) : TREE_TYPE (d);
  c.helper = c.byref || c_block_type_needs_helper (type);
  c.flags = c.byref ? BLOCK_FIELD_IS_BYREF : c_block_field_flags (type);
  c.field = make_field (DECL_NAME (d)
			? IDENTIFIER_POINTER (DECL_NAME (d)) : "capture", type);
  chain_field (&b->fields, &b->last_field, c.field);
  c.proxy = NULL_TREE;
  if (DECL_NAME (d) && b->fndecl && c_block_bind_debug_decl)
    {
      /* The variable of the enclosing function, as the debugger shows it
	 in the block.  */
      tree ref = build3 (COMPONENT_REF, type, self_ref (b), c.field,
			 NULL_TREE);
      tree vtype, expr;
      if (c.byref)
	{
	  vtype = c_block_byref_value_type (d);
	  expr = byref_value_of (build_fold_indirect_ref (ref));
	}
      else
	{
	  vtype = build_qualified_type (type, TYPE_QUAL_CONST);
	  expr = ref;
	}
      c.proxy = make_debug_decl (d, vtype, expr, b->fndecl);
      if (!c.byref)
	TREE_READONLY (c.proxy) = 1;
      c_block_bind_debug_decl (c.proxy, true);
    }
  b->caps.safe_push (c);
  return &b->caps[b->caps.length () - 1];
}

/* Return true if EXPR is the variable that a block uses for the variable D
   of an enclosing function.  */

bool
c_block_capture_of_p (tree expr, tree d)
{
  STRIP_NOPS (expr);
  for (c_block_ctx *b = c_cur_block; b; b = b->outer)
    for (unsigned i = 0; i < b->caps.length (); i++)
      if (b->caps[i].decl == d
	  && (expr == b->caps[i].proxy
	      || (TREE_CODE (expr) == COMPONENT_REF
		  && TREE_OPERAND (expr, 1) == b->caps[i].field)))
	return true;
  return false;
}

/* A reference to the captured variable D inside block B, as a read-only
   lvalue.  For a __block variable it is the byref structure.  */

static tree
capture_ref (c_block_ctx *b, tree d)
{
  c_block_capture *c = find_capture (b, d);
  tree type = TREE_TYPE (c->field);
  tree ref = build3 (COMPONENT_REF, type, self_ref (b), c->field, NULL_TREE);
  if (c->byref)
    return build_fold_indirect_ref (ref);
  ref = build3 (COMPONENT_REF, build_qualified_type (type, TYPE_QUAL_CONST),
		self_ref (b), c->field, NULL_TREE);
  TREE_READONLY (ref) = 1;
  return ref;
}

/* The value used to initialize the capture of D in a block that is
   created in the function of OUTER (NULL for the outermost function).  */

static tree
capture_source (c_block_ctx *outer, tree d, bool byref)
{
  if (!outer || DECL_CONTEXT (d) == outer->fndecl)
    return byref ? build_fold_addr_expr (d) : d;
  tree r = capture_ref (outer, d);
  return byref ? build_fold_addr_expr (r) : r;
}

bool
c_block_byref_decl_p (const_tree d)
{
  return (VAR_P (d) && DECL_ATTRIBUTES (d)
	  && lookup_attribute ("__block_byref", DECL_ATTRIBUTES (d)));
}

/* A __block variable of reference type holds a pointer to the object, in a
   member that has one of these names.  */

static bool
byref_reference_field_p (tree field)
{
  return (DECL_NAME (field)
	  && (!strcmp (IDENTIFIER_POINTER (DECL_NAME (field)), "value_lref")
	      || !strcmp (IDENTIFIER_POINTER (DECL_NAME (field)),
			  "value_rref")));
}

/* Return 1 if the __block variable D is an lvalue reference, 2 for an
   rvalue reference, and 0 otherwise.  */

int
c_block_byref_reference_p (tree d)
{
  tree last = NULL_TREE;
  for (tree f = TYPE_FIELDS (TREE_TYPE (d)); f; f = DECL_CHAIN (f))
    last = f;
  if (!byref_reference_field_p (last))
    return 0;
  return !strcmp (IDENTIFIER_POINTER (DECL_NAME (last)), "value_lref") ? 1 : 2;
}

/* The value of the __block variable whose byref structure is S.  */

static tree
byref_value_of (tree s)
{
  tree rec = TREE_TYPE (s);
  tree fwd = NULL_TREE, value = NULL_TREE;
  for (tree f = TYPE_FIELDS (rec); f; f = DECL_CHAIN (f))
    {
      if (!fwd)
	fwd = DECL_CHAIN (f);
      value = f;
    }
  tree p = build3 (COMPONENT_REF, TREE_TYPE (fwd), s, fwd, NULL_TREE);
  tree t = build_fold_indirect_ref (p);
  tree ref = build3 (COMPONENT_REF, TREE_TYPE (value), t, value, NULL_TREE);
  if (byref_reference_field_p (value))
    return build_fold_indirect_ref (ref);
  return ref;
}

tree
c_block_byref_value_type (tree d)
{
  tree last = NULL_TREE;
  for (tree f = TYPE_FIELDS (TREE_TYPE (d)); f; f = DECL_CHAIN (f))
    last = f;
  if (byref_reference_field_p (last))
    return TREE_TYPE (TREE_TYPE (last));
  return TREE_TYPE (last);
}

/* The value member of the byref structure D itself, not the one of the
   heap copy.  */

tree
c_block_byref_own_value (tree d)
{
  tree f = NULL_TREE;
  for (tree t = TYPE_FIELDS (TREE_TYPE (d)); t; t = DECL_CHAIN (t))
    f = t;
  return build3 (COMPONENT_REF, TREE_TYPE (f), d, f, NULL_TREE);
}

tree
c_block_byref_value (tree s)
{
  return byref_value_of (s);
}

/* Called for every reference to a variable.  Replace references to
   variables of enclosing functions and to __block variables.  */

tree
c_block_adjust_ref (tree d)
{
  if (!VAR_P (d) && TREE_CODE (d) != PARM_DECL)
    return d;
  bool byref = c_block_byref_decl_p (d);
  tree ctx = DECL_CONTEXT (d);
  if (byref)
    {
      TREE_USED (d) = 1;
      DECL_READ_P (d) = 1;
    }
  if (TREE_STATIC (d) || DECL_EXTERNAL (d) || !ctx
      || TREE_CODE (ctx) != FUNCTION_DECL)
    return d;
  tree r = d;
  /* The artificial parameters are those of the invoke functions, except
     for the 'self' of an Objective-C method.  */
  if (c_cur_block && c_cur_block->fndecl && ctx != c_cur_block->fndecl
      && (!DECL_ARTIFICIAL (d)
	  || (c_dialect_objc () && DECL_NAME (d)
	      && !strcmp (IDENTIFIER_POINTER (DECL_NAME (d)), "self"))))
    {
      tree dt = TREE_TYPE (d);
      if (byref)
	dt = c_block_byref_value_type (d);
      /* sizeof and the like do not evaluate the array, which is why Clang
	 allows them; no capture is needed either.  */
      if (c_inhibit_evaluation_warnings
	  && (TREE_CODE (dt) == ARRAY_TYPE
	      || variably_modified_type_p (dt, NULL_TREE)))
	return d;
      if (variably_modified_type_p (dt, NULL_TREE))
	{
	  error_at (input_location, "cannot refer to declaration with a "
		    "variably modified type inside block");
	  return error_mark_node;
	}
      if (TREE_CODE (dt) == ARRAY_TYPE)
	{
	  error_at (input_location, "cannot refer to declaration with an "
		    "array type inside block");
	  return error_mark_node;
	}
      c_block_capture *c = find_capture (c_cur_block, d);
      /* The capture reads the variable.  */
      TREE_USED (d) = 1;
      DECL_READ_P (d) = 1;
      if (c->proxy)
	return c->proxy;
      r = capture_ref (c_cur_block, d);
    }
  return byref ? byref_value_of (r) : r;
}

/* The layout string of the value of a __block variable of the structure,
   union or array type VALTYPE, or NULL_TREE.  The words with objects are
   unretained, since the structure is not retained.  Like Clang, give every
   structure and union a layout string, which is empty without objects.  */

static tree
byref_extended_layout (tree valtype)
{
  if (!c_dialect_objc ()
      || (TREE_CODE (valtype) != RECORD_TYPE
	  && TREE_CODE (valtype) != UNION_TYPE
	  && TREE_CODE (valtype) != ARRAY_TYPE))
    return NULL_TREE;
  layout_builder lb;
  lb.pos = 0;
  lb.object_kind = LAYOUT_UNRETAINED;
  lb.byref_ok = false;
  if (TREE_CODE (valtype) == UNION_TYPE)
    {
      /* The words with objects of any member count.  A union inside
	 another type has no objects for the layout of a block, as in
	 Clang.  */
      for (tree f = TYPE_FIELDS (valtype); f; f = DECL_CHAIN (f))
	if (TREE_CODE (f) == FIELD_DECL && !DECL_BIT_FIELD (f))
	  layout_walk_member (lb, TREE_TYPE (f), 0);
    }
  else
    layout_walk (lb, valtype, 0);
  if (lb.runs.empty () && TREE_CODE (valtype) == ARRAY_TYPE)
    return NULL_TREE;
  return layout_value (lb);
}

/* The bits of the flags of the byref structure of a __block variable of
   type VALTYPE that describe the layout of the value.  Only Objective-C
   has them.  */

int
c_block_byref_flags (tree valtype)
{
  if (!c_dialect_objc ())
    return 0;
  if (c_block_field_flags (valtype))
    return C_BLOCK_BYREF_LAYOUT_UNRETAINED;
  if (byref_extended_layout (valtype))
    return C_BLOCK_BYREF_LAYOUT_EXTENDED;
  return C_BLOCK_BYREF_LAYOUT_NON_OBJECT;
}

/* Return true if the __block variable of type VALTYPE has the helpers that
   copy and dispose of the value.  Clang gives one to every class, even if
   its copy constructor and destructor are trivial.  */

static bool
byref_needs_helper (tree valtype)
{
  if (c_block_type_needs_helper (valtype))
    return true;
  return (c_dialect_cxx () && TREE_CODE (valtype) == RECORD_TYPE
	  && COMPLETE_TYPE_P (valtype) && !c_block_byref_record_p (valtype));
}

/* The type of the byref structure of a __block variable of type VALTYPE.  */

tree
c_block_byref_type (tree valtype)
{
  tree head = NULL_TREE, last = NULL_TREE;
  tree rec = make_node (RECORD_TYPE);
  bool helper = byref_needs_helper (valtype);
  chain_field (&head, &last, make_field ("isa", ptr_type_node));
  chain_field (&head, &last, make_field ("forwarding",
					 build_pointer_type (rec)));
  chain_field (&head, &last, make_field ("flags", integer_type_node));
  chain_field (&head, &last, make_field ("size", unsigned_type_node));
  if (helper)
    {
      chain_field (&head, &last, make_field ("byref_keep", ptr_type_node));
      chain_field (&head, &last, make_field ("byref_destroy", ptr_type_node));
    }
  if (byref_extended_layout (valtype))
    chain_field (&head, &last, make_field ("layout", ptr_type_node));
  if (TREE_CODE (valtype) == REFERENCE_TYPE)
    /* The reference is stored as a pointer to the object.  */
    chain_field (&head, &last,
		 make_field (TYPE_REF_IS_RVALUE (valtype) ? "value_rref"
							  : "value_lref",
			     build_pointer_type (TREE_TYPE (valtype))));
  else
    chain_field (&head, &last, make_field ("value", valtype));
  finish_record (rec, "__block_byref", head, true);
  /* The variable itself is an object of its declared type.  */
  DECL_NONADDRESSABLE_P (last) = 0;
  return rec;
}

static tree
field_ref (tree obj, tree rec, int n)
{
  tree f = TYPE_FIELDS (rec);
  while (n--)
    f = DECL_CHAIN (f);
  return build3 (COMPONENT_REF, TREE_TYPE (f), obj, f, NULL_TREE);
}

static tree
assign (tree lhs, tree rhs)
{
  tree t = build2 (MODIFY_EXPR, TREE_TYPE (lhs), lhs, rhs);
  TREE_SIDE_EFFECTS (t) = 1;
  return t;
}

/* Append "FIELD N of D = VALUE" to LIST.  */

static void
append_field_init (tree *list, tree d, int n, tree value)
{
  append_to_statement_list (assign (field_ref (d, TREE_TYPE (d), n), value),
			    list);
}

/* Statements that set up the byref structure D, except for the value.  */

tree
c_block_byref_prolog (tree d)
{
  tree rec = TREE_TYPE (d);
  tree list = alloc_stmt_list ();
  tree vlast = NULL_TREE;
  for (tree f = TYPE_FIELDS (rec); f; f = DECL_CHAIN (f))
    vlast = f;
  /* The fifth member is the keep function of a structure with helpers, the
     layout string or the value; the layout string follows the helpers.  */
  tree fifth = DECL_CHAIN (DECL_CHAIN (DECL_CHAIN (DECL_CHAIN
						   (TYPE_FIELDS (rec)))));
  bool helper = !strcmp (IDENTIFIER_POINTER (DECL_NAME (fifth)),
			 "byref_keep");
  int ext_idx = helper ? 6 : 4;
  tree extf = fifth;
  if (helper)
    extf = DECL_CHAIN (DECL_CHAIN (fifth));
  bool ext = !strcmp (IDENTIFIER_POINTER (DECL_NAME (extf)), "layout");
  bool ref = byref_reference_field_p (vlast);
  int flags = helper ? BLOCK_BYREF_HAS_COPY_DISPOSE : 0;
  /* Clang gives a reference no layout.  */
  if (c_dialect_objc () && ref)
    flags |= C_BLOCK_BYREF_LAYOUT_NON_OBJECT;
  else
    flags |= c_block_byref_flags (TREE_TYPE (vlast));
  append_field_init (&list, d, 0, null_pointer_node);
  append_field_init (&list, d, 1, build_fold_addr_expr (d));
  append_field_init (&list, d, 2, build_int_cst (integer_type_node, flags));
  append_field_init (&list, d, 3, fold_convert (unsigned_type_node,
						TYPE_SIZE_UNIT (rec)));
  if (ext)
    append_field_init (&list, d, ext_idx,
		       byref_extended_layout (TREE_TYPE (vlast)));
  if (helper)
    {
      static int n;
      tree ptype = build_pointer_type (rec);
      tree keep, destroy;
      if (c_block_cxx_byref_helper)
	{
	  keep = c_block_cxx_byref_helper (rec, true);
	  destroy = c_block_cxx_byref_helper (rec, false);
	}
      else
	{
	  keep = make_helper ("__byref_keep_helper", n, 2, ptype,
			      byref_helper_body, NULL);
	  destroy = make_helper ("__byref_dispose_helper", n++, 1, ptype,
				 byref_helper_body, NULL);
	}
      append_field_init (&list, d, 4,
			 fold_convert (ptr_type_node,
				       build_fold_addr_expr (keep)));
      append_field_init (&list, d, 5,
			 fold_convert (ptr_type_node,
				       build_fold_addr_expr (destroy)));
    }
  return list;
}

/* The __block variable DECL has the byref structure as its type, which is
   what the debug info shows for it.  Hide DECL there and return a variable
   for the debug info that has the type of the value and the location EXPR,
   the value in the structure that the forwarding pointer selects.  */

tree
c_block_byref_debug_decl (tree decl, tree expr)
{
  tree p = make_debug_decl (decl, TREE_TYPE (expr), expr,
			    DECL_CONTEXT (decl));
  DECL_IGNORED_P (decl) = 1;
  return p;
}

static GTY((cache)) type_tree_cache_map *block_debug_type_map;

/* Return the type that stands for the block pointer type TYPE in the debug
   info, or NULL_TREE: a pointer to a structure with the layout of a block
   literal, flagged as a block.  Debuggers use the flag to show the block as
   a function and its captured variables.  */

tree
c_block_debug_type (const_tree type)
{
  if (!c_block_pointer_type_p (type))
    return NULL_TREE;
  tree key = const_cast<tree> (type);
  if (tree *slot = hash_map_safe_get (block_debug_type_map, key))
    return *slot;

  tree dhead = NULL_TREE, dlast = NULL_TREE;
  tree drec = make_node (RECORD_TYPE);
  chain_field (&dhead, &dlast, make_field ("reserved",
					   long_unsigned_type_node));
  chain_field (&dhead, &dlast, make_field ("Size", long_unsigned_type_node));
  finish_record (drec, "__block_descriptor", dhead);
  /* A TYPE_DECL of C++ gets the name "typedef X X" in the debug info.  */
  TYPE_NAME (drec) = get_identifier ("__block_descriptor");
  TYPE_ARTIFICIAL (drec) = 0;
  TYPE_ATTRIBUTES (drec) = tree_cons (get_identifier ("__block_debug"),
				      NULL_TREE, NULL_TREE);

  tree head = NULL_TREE, last = NULL_TREE;
  tree rec = make_node (RECORD_TYPE);
  chain_field (&head, &last, make_field ("__isa", ptr_type_node));
  chain_field (&head, &last, make_field ("__flags", integer_type_node));
  chain_field (&head, &last, make_field ("__reserved", integer_type_node));
  chain_field (&head, &last,
	       make_field ("__FuncPtr", build_pointer_type (TREE_TYPE (type))));
  chain_field (&head, &last,
	       make_field ("__descriptor", build_pointer_type (drec)));
  finish_record (rec, "__block_literal_generic", head);
  TYPE_NAME (rec) = NULL_TREE;
  TYPE_ARTIFICIAL (rec) = 0;
  TYPE_ATTRIBUTES (rec) = tree_cons (get_identifier ("__block_debug"),
				     NULL_TREE, NULL_TREE);
  tree result = build_pointer_type (rec);
  hash_map_safe_put<hm_ggc> (block_debug_type_map, key, result);
  return result;
}

/* Return the function pointer to call a block through, and the block
   pointer to pass as first argument in *BLK.  BLK is an expression that
   can be evaluated twice.  */

tree
c_block_invoke_fn (tree blk, tree *self)
{
  tree invoke_field;
  tree hdr = header_type (&invoke_field);
  tree fntype = TREE_TYPE (TREE_TYPE (blk));
  tree args = TYPE_ARG_TYPES (fntype);
  tree nargs = args ? tree_cons (NULL_TREE, ptr_type_node, args) : NULL_TREE;
  tree nft = build_function_type (TREE_TYPE (fntype), nargs);
  if (TYPE_ATTRIBUTES (fntype))
    nft = build_type_attribute_variant
      (nft, c_block_adjust_attributes (TYPE_ATTRIBUTES (fntype), false));
  tree p = fold_convert (build_pointer_type (hdr), blk);
  tree inv = build3 (COMPONENT_REF, ptr_type_node, build_fold_indirect_ref (p),
		     invoke_field, NULL_TREE);
  *self = fold_convert (ptr_type_node, blk);
  return fold_convert (build_pointer_type (nft), inv);
}

/* Finish the block B, whose invoke function has been parsed, and return
   the expression for the block literal.  FNTYPE is the function type
   without the hidden parameter.  */

tree
c_block_finish (c_block_ctx *b, location_t loc, tree fntype)
{
  (void) loc;
  c_cur_block = b->outer;
  c_block_layout (b);
  bool helpers = false;
  for (unsigned i = 0; i < b->caps.length (); i++)
    helpers |= b->caps[i].helper;
  tree rec = b->record;
  unsigned flags = b->caps.is_empty () ? BLOCK_IS_GLOBAL : 0;
  if (helpers)
    flags |= BLOCK_HAS_COPY_DISPOSE;
  if (aggregate_value_p (TREE_TYPE (fntype), fntype))
    flags |= BLOCK_USE_STRET;

  tree copy = NULL_TREE, disp = NULL_TREE;
  if (helpers)
    {
      tree ptype = build_pointer_type (rec);
      copy = make_helper ("__copy_helper_block", b->id, 2, ptype,
			  literal_helper_body, b);
      disp = make_helper ("__destroy_helper_block", b->id, 1, ptype,
			  literal_helper_body, b);
    }
  tree sig = c_block_signature (fntype, NULL_TREE, b->ret_quals);
  if (sig)
    flags |= C_BLOCK_HAS_SIGNATURE;
  /* Objective-C describes the objects among the captured variables.  */
  tree layout = NULL_TREE;
  if (sig && c_dialect_objc () && !b->caps.is_empty ())
    {
      layout = c_block_extended_layout (rec);
      flags |= C_BLOCK_HAS_EXTENDED_LAYOUT;
    }
  tree desc = c_block_build_descriptor (rec, b->id, copy, disp, sig, layout);
  vec<constructor_elt, va_gc> *v = NULL;
  c_block_header_init (&v, rec, b->caps.is_empty (), flags, b->fndecl, desc);
  /* The captures follow the descriptor field.  */
  tree f = TYPE_FIELDS (rec);
  for (int i = 0; i < 4; i++)
    f = DECL_CHAIN (f);
  bool global = b->caps.is_empty ();
  for (unsigned i = 0; i < b->caps.length (); i++)
    {
      f = DECL_CHAIN (f);
      c_block_capture &c = b->caps[i];
      CONSTRUCTOR_APPEND_ELT (v, f, capture_source (b->outer, c.decl,
						    c.byref));
    }
  tree lit = build_decl (UNKNOWN_LOCATION, VAR_DECL, NULL_TREE, rec);
  DECL_ARTIFICIAL (lit) = 1;
  DECL_IGNORED_P (lit) = 1;
  TREE_USED (lit) = 1;
  tree init = build_constructor (rec, v);
  DECL_INITIAL (lit) = init;
  tree bptype = c_build_block_pointer_type (fntype);
  tree res;
  if (global)
    {
      TREE_STATIC (lit) = 1;
      TREE_CONSTANT (init) = 1;
      TREE_STATIC (init) = 1;
      DECL_NAME (lit) = NULL_TREE;
      char lname[48];
      snprintf (lname, sizeof lname, "__block_literal_global_%d", b->id);
      DECL_NAME (lit) = get_identifier (lname);
      rest_of_decl_compilation (lit, 1, 0);
      res = fold_convert (bptype, build_fold_addr_expr (lit));
    }
  else
    {
      DECL_CONTEXT (lit) = current_function_decl;
      TREE_ADDRESSABLE (lit) = 1;
      tree dexpr = build1 (DECL_EXPR, void_type_node, lit);
      tree cl = build1 (COMPOUND_LITERAL_EXPR, rec, dexpr);
      res = build2 (COMPOUND_EXPR, bptype, cl,
		    fold_convert (bptype, build_fold_addr_expr (lit)));
      TREE_SIDE_EFFECTS (res) = 1;
    }
  b->caps.release ();
  XDELETE (b);
  return res;
}

#include "gt-c-family-c-blocks.h"
