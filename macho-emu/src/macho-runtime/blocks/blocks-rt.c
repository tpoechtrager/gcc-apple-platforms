/* A small blocks runtime for the emulator (single thread, malloc based).
   It follows Block_private.h of the blocks runtime: the flags, the layout of
   the descriptor and of the byref structure.  The C library of the emulator
   has no blocks runtime, so a test that uses blocks links this file.  */
#include <stdlib.h>
#include <string.h>

void *_NSConcreteStackBlock[32];
void *_NSConcreteGlobalBlock[32];
void *_NSConcreteMallocBlock[32];

enum
{
  BLOCK_REFCOUNT_MASK = 0xffff,
  BLOCK_NEEDS_FREE = 1 << 24,
  BLOCK_HAS_COPY_DISPOSE = 1 << 25,
  BLOCK_IS_GLOBAL = 1 << 28
};
enum
{
  FIELD_IS_OBJECT = 3,
  FIELD_IS_BLOCK = 7,
  FIELD_IS_BYREF = 8,
  FIELD_IS_WEAK = 16,
  BYREF_CALLER = 128
};

struct descriptor
{
  unsigned long reserved;
  unsigned long size;
  void (*copy) (void *, const void *);
  void (*dispose) (const void *);
};

struct layout
{
  void *isa;
  int flags;
  int reserved;
  void (*invoke) (void);
  struct descriptor *descriptor;
};

struct byref
{
  void *isa;
  struct byref *forwarding;
  int flags;
  unsigned size;
  void (*keep) (struct byref *, struct byref *);
  void (*destroy) (struct byref *);
};

void *
_Block_copy (const void *arg)
{
  struct layout *b = (struct layout *) arg;
  if (!b)
    return 0;
  if (b->flags & BLOCK_NEEDS_FREE)
    {
      b->flags++;
      return b;
    }
  if (b->flags & BLOCK_IS_GLOBAL)
    return b;
  struct layout *r = malloc (b->descriptor->size);
  if (!r)
    return 0;
  memmove (r, b, b->descriptor->size);
  r->flags = (r->flags & ~BLOCK_REFCOUNT_MASK) | BLOCK_NEEDS_FREE | 1;
  r->isa = _NSConcreteMallocBlock;
  if (r->flags & BLOCK_HAS_COPY_DISPOSE)
    r->descriptor->copy (r, b);
  return r;
}

void
_Block_release (const void *arg)
{
  struct layout *b = (struct layout *) arg;
  if (!b || !(b->flags & BLOCK_NEEDS_FREE))
    return;
  if ((--b->flags & BLOCK_REFCOUNT_MASK) == 0)
    {
      if (b->flags & BLOCK_HAS_COPY_DISPOSE)
	b->descriptor->dispose (b);
      free (b);
    }
}

void
_Block_object_assign (void *dest, const void *object, const int flags)
{
  switch (flags & ~(FIELD_IS_WEAK | BYREF_CALLER))
    {
    case FIELD_IS_BYREF:
      {
	struct byref *src = ((struct byref *) object)->forwarding;
	if (!(src->flags & BLOCK_NEEDS_FREE))
	  {
	    struct byref *c = malloc (src->size);
	    memmove (c, src, src->size);
	    /* One reference for the variable, one for the block.  */
	    c->flags = (src->flags & ~BLOCK_REFCOUNT_MASK) | BLOCK_NEEDS_FREE | 2;
	    c->forwarding = c;
	    src->forwarding = c;
	    if (src->flags & BLOCK_HAS_COPY_DISPOSE)
	      src->keep (c, src);
	    *(void **) dest = c;
	  }
	else
	  {
	    src->flags++;
	    *(void **) dest = src;
	  }
	break;
      }
    case FIELD_IS_BLOCK:
      *(void **) dest = _Block_copy (object);
      break;
    default:
      *(const void **) dest = object;
      break;
    }
}

void
_Block_object_dispose (const void *object, const int flags)
{
  switch (flags & ~(FIELD_IS_WEAK | BYREF_CALLER))
    {
    case FIELD_IS_BYREF:
      {
	struct byref *src = ((struct byref *) object)->forwarding;
	if (!(src->flags & BLOCK_NEEDS_FREE))
	  break;
	if ((--src->flags & BLOCK_REFCOUNT_MASK) == 0)
	  {
	    if (src->flags & BLOCK_HAS_COPY_DISPOSE)
	      src->destroy (src);
	    free (src);
	  }
	break;
      }
    case FIELD_IS_BLOCK:
      _Block_release (object);
      break;
    default:
      break;
    }
}
