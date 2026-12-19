/* In C before C23, `int f();` declares f without a prototype.  After a
   prototype of f, the declaration inherits the prototype's parameters, which
   it does not write: it keeps its empty `()`.  A declarator written through
   a typedef or typeof of such a function type inherits them as well. */

typedef int T;

int add(int, int);
int add();
int add(int a, int b) { return a + b; }
int add();

void fill(int *p);
void fill();
void fill(int *p) { *p = 7; }

int none(void);
int none() { return 0; }

static int twice(T x);
static int twice();
static int twice(T x) { return 2 * x; }

struct Shape {
  int sides;
};
int shape(struct Shape *p);
int shape();
int shape(struct Shape *p) { return p->sides; }

int grouped(int);
int grouped_object, grouped();
int grouped(int x) { return x; }

typedef int Unprototyped();
int aliased(int);
Unprototyped aliased;
int aliased(int x) { return x + 1; }

int aliased_void(void);
Unprototyped aliased_void, aliased_other;
int aliased_void(void) { return 1; }
int aliased_other() { return 2; }

int typed(int);
__typeof__(int()) typed;
int typed(int x) { return x - 1; }

int (*pointer)(int, int) = add;

int block_scope(void) {
  int add();
  return add(1, 2);
}

int main(void) {
  int value = 0;
  struct Shape triangle = {3};
  fill(&value);
  return add(value, -7) + none() + twice(2) - 4 + shape(&triangle) - 3 +
         grouped(0) + pointer(1, -1) + block_scope() - 3 + aliased(-1) +
         aliased_void() + aliased_other() + typed(1) - 3;
}
