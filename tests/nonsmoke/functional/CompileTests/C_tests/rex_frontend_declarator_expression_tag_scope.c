/* A tag defined in an expression of a function declarator belongs to the
   scope C gives it: a return type's array bound is in the scope enclosing
   the declarator (file or block scope), and a tag in a nested prototype is
   owned by the outer function's declarator when its type is re-spelled. */

int (*file_scope_bound(void))[sizeof(struct { int x; })];

int (*cast_bound(void))[sizeof((struct CastTag { int x; } *)0)];

void block_scope_bound(void) {
  if (1) {
    int (*local(void))[sizeof(struct { unsigned int bit : 1; })];
    (void)local;
  }
}

void nested_prototype(int (*callback)(enum Choice{first, second} value));

void old_style(callback) int callback(enum Kind{kind_a, kind_b});
{
}

int main(void) { return 0; }
