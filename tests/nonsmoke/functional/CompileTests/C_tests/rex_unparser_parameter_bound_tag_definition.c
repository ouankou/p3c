/* A tag defined in an expression of a function's own parameter type is
   declared in that function's prototype scope.  In a definition, that scope
   continues into the body, which can use the tag. */

void prototype_bound(int n, int a[sizeof(struct PrototypeTag { int x; })]);

int definition_bound(int n, int a[sizeof(struct DefinitionTag { int x; })]) {
  struct DefinitionTag tag;
  tag.x = n;
  return tag.x + a[0];
}

int main(void) {
  int values[4] = {0};
  return definition_bound(0, values);
}
