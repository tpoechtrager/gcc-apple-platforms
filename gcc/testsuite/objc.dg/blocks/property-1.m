/* A property of block type warns about retain, as Clang does.  */
/* { dg-do compile } */

@interface A
{
  void (^ivb) (void);
}
@property (retain) void (^blk) (void);	/* { dg-warning "block property does not copy the block" } */
@property (copy) void (^blk2) (void);
@property (assign) void (^blk3) (void);
@end
