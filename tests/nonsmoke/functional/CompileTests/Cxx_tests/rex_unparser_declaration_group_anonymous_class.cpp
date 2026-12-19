// A comma-separated declaration writes its declaration specifiers once, in its
// first declarator's declaration.  A later declarator's type is the anonymous
// class defined there, and printing that type on its own spells the same
// definition.
struct {
  int x;
} first[2], second;

typedef struct {
  int a;
} Value, *ValuePointer;

union {
  int i;
  float f;
} u_first, *u_second;

int sum(Value v, ValuePointer p) { return v.a + p->a; }

int main() {
  struct {
    int y;
  } local_first, local_second[3];
  first[1].x = 1;
  second.x = 2;
  Value v = {3};
  u_second = &u_first;
  u_second->i = 4;
  local_second[2].y = 5;
  local_first.y = 0;
  return sum(v, &v) + second.x + first[1].x + u_first.i + local_second[2].y +
         local_first.y - 18;
}
