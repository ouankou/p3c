/* In C, a struct or union defined in a parameter declaration belongs to the
   function's prototype scope.  Clang moves a named one into its function but
   leaves an anonymous one in the enclosing context, between the previous
   declaration and the function. */

void declared(struct { int y; } p);
void declared_pointer(struct { int y; } * p);
void declared_two(
    struct { int a; } x,
    union {
      int b;
      float c;
    } y);
void declared_nested(struct {
  struct {
    int z;
  } in;
  int y;
} p);
void declared_bound(int (*q)[sizeof(struct { int y; })]);

/* A later member of a comma-separated declaration. */
void declared_first(struct { int y; } p), declared_second(void);
void declared_after(void), declared_later(struct { int y; } p);
int declared_object, declared_member(union { int u; } q);
void declared_before(void),
    declared_bounds(int (*q)[sizeof(struct { char c; })]);

int defined(struct { int y; } * p) { return p == 0 ? 1 : p->y; }
int defined_bound(int (*q)[sizeof(struct { int y; })]) { return q == 0; }

int block_scope(void) {
  int local_function(struct { int y; } p);
  int local_object = 2, local_member(union { int u; } q);
  return local_object;
}

int main(void) { return defined(0) + defined_bound(0) + block_scope() - 4; }
