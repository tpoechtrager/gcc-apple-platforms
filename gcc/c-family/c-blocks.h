/* Declarations for the blocks extension (-fblocks) of C and C++.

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

#ifndef GCC_C_BLOCKS_H
#define GCC_C_BLOCKS_H

/* A variable of an enclosing function that a block uses.  */
struct c_block_capture
{
  tree decl;
  tree field;
  /* DECL is a __block variable and the field holds a pointer to its
     byref structure.  */
  bool byref;
  /* The copy and dispose helpers of the block must handle the field.  */
  bool helper;
  /* The flags of _Block_object_assign for the field: C_BLOCK_FIELD_IS_BYREF,
     _OBJECT or _BLOCK, or 0 for a field of another kind.  */
  int flags;
  /* A variable with the name and the type of DECL, whose value is the
     captured one.  The body of the block uses it and the debug info
     describes it.  */
  tree proxy;
};

/* State of a block literal that is being parsed.  The block body is a
   function (the invoke function) whose first parameter points to the
   block literal.  */
struct c_block_ctx
{
  c_block_ctx *outer;
  tree fndecl;
  tree self;
  tree record;
  tree fields;
  tree last_field;
  vec<c_block_capture> caps;
  /* The return type is taken from the first return statement.  */
  bool ret_inferred;
  bool ret_seen;
  /* The type qualifiers of the declared return type.  */
  int ret_quals;
  int id;
};

extern c_block_ctx *c_cur_block;
extern bool (*c_block_cxx_needs_helper) (tree);
extern tree (*c_block_cxx_byref_helper) (tree, bool);
extern void (*c_block_cxx_decl_hook) (tree);
extern bool (*c_block_cxx_fixed_enum_p) (tree);
extern bool (*c_block_cxx_base_field_p) (tree);
extern void (*c_block_bind_debug_decl) (tree, bool);

extern tree c_build_block_pointer_type (tree);
extern bool c_block_pointer_type_p (const_tree);
extern bool c_block_stack_literal_p (tree);
extern bool c_block_invoke_name (std::string &);
extern bool c_block_invalid_binop (location_t, enum tree_code, tree, tree,
				   bool);
extern c_block_ctx *c_block_start (void);
extern tree c_block_self_parm (c_block_ctx *);
extern void c_block_set_fndecl (c_block_ctx *, tree);
extern tree c_block_adjust_attributes (tree, bool);
extern void c_block_layout (c_block_ctx *);
extern tree c_block_finish (c_block_ctx *, location_t, tree);
extern tree c_block_adjust_ref (tree);
extern bool c_block_capture_of_p (tree, tree);
extern bool c_block_byref_decl_p (const_tree);
extern tree c_block_byref_type (tree);
extern tree c_block_byref_prolog (tree);
extern tree c_block_byref_value (tree);
extern int c_block_byref_reference_p (tree);
extern tree c_block_byref_own_value (tree);
extern tree c_block_byref_value_type (tree);
extern tree c_block_invoke_fn (tree, tree *);
extern tree c_block_byref_debug_decl (tree, tree);
extern tree c_block_debug_type (const_tree);
extern bool c_block_debug_decl_p (const_tree);
extern void c_block_set_return_type (c_block_ctx *, tree);
extern bool c_block_type_needs_helper (tree);
/* A captured variable to place in a block literal: its field, and the
   rank among the variables of the same alignment, see capture_rank.  */
struct c_block_order_item
{
  tree field;
  int rank;
};

extern unsigned c_block_capture_align (tree);
extern void c_block_order_captures (vec<c_block_order_item> &);
extern void c_block_set_capture_align (tree);
extern int c_block_field_flags (tree);
extern tree c_block_extended_layout (tree);
extern int c_block_byref_flags (tree);
extern tree c_block_make_function (const char *, int, tree, tree,
				   tree (*) (void *, tree, tree), void *);
extern tree c_block_make_variadic_thunk (const char *, int, tree, tree, tree,
					 HOST_WIDE_INT);
extern tree c_block_runtime_call (tree, tree, int);
extern bool c_block_byref_record_p (const_tree);
extern tree c_block_build_descriptor (tree, int, tree, tree, tree,
				      tree = NULL_TREE);
extern tree c_block_signature (tree, tree = NULL_TREE, int = 0);
extern void c_block_header_init (vec<constructor_elt, va_gc> **, tree, bool,
				 unsigned, tree, tree);
extern tree c_block_literal_record (const char *, tree);
extern int c_block_next_id (void);

/* Flags of block literals and byref structures (Block_private.h).  */
#define C_BLOCK_HAS_COPY_DISPOSE (1 << 25)
#define C_BLOCK_HAS_CXX_OBJ (1 << 26)
#define C_BLOCK_IS_GLOBAL (1 << 28)
#define C_BLOCK_USE_STRET (1 << 29)
#define C_BLOCK_HAS_SIGNATURE (1 << 30)
#define C_BLOCK_HAS_EXTENDED_LAYOUT (1u << 31)
#define C_BLOCK_FIELD_IS_OBJECT 3
#define C_BLOCK_FIELD_IS_BLOCK 7
#define C_BLOCK_FIELD_IS_BYREF 8
#define C_BLOCK_BYREF_CALLER 128
/* Kinds of the layout of the value of a byref structure, which the
   compiler writes into its flags in Objective-C.  */
#define C_BLOCK_BYREF_LAYOUT_EXTENDED (1 << 28)
#define C_BLOCK_BYREF_LAYOUT_NON_OBJECT (2 << 28)
#define C_BLOCK_BYREF_LAYOUT_UNRETAINED (5 << 28)

#endif
