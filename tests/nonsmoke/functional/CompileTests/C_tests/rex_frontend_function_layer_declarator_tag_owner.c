/* A declarator owns the tag that its declaration specifiers define, also
   when the declarator has a function layer: the specifiers then write the
   function's return type.  C++ forbids a definition there. */

struct Point {
  int x, y;
} (*make_point)(void);
struct Pair {
  int first, second;
} *(*make_pair)(struct Pair *), pair_object;
struct Nested {
  int value;
} (*(*make_maker)(void))(void);
struct Table {
  int cells;
} (*table_makers[2])(void);
struct Twice {
  int value;
} (*first_twice)(void), (*second_twice)(void);
enum Level { LOW, HIGH } (*make_level)(void);

typedef struct Size {
  int width;
} (*SizeMaker)(void);
typedef struct Area {
  int value;
} AreaMaker(void);

struct Holder {
  struct Inner {
    int value;
  } (*make_inner)(void);
  int count;
};

static struct Point origin(void) {
  struct Point point = {0, 0};
  return point;
}

static struct Size unit(void) {
  struct Size size = {1};
  return size;
}

AreaMaker area;
struct Area area(void) {
  struct Area value = {2};
  return value;
}

static int block_scope(void) {
  struct Local {
    int value;
  } (*make_local)(void) = 0;
  struct Local local = {3};
  return local.value + (make_local != 0);
}

static int expressions(void) {
  int size = (int)sizeof(struct Measured { int value; } (*)(void));
  void *cast = (struct Cast { int value; } (*)(void))0;
  struct Measured measured = {4};
  struct Cast casted = {5};
  return measured.value + casted.value + (size == 0) + (cast != 0);
}

int main(void) {
  struct Pair pair = {6, 7};
  struct Nested nested = {8};
  struct Table table = {9};
  struct Twice twice = {10};
  struct Inner inner = {11};
  struct Holder holder = {0, 12};
  enum Level level = HIGH;
  SizeMaker make_size = unit;
  make_point = origin;
  pair_object = pair;
  return make_point().x + make_size().width + area().value + block_scope() +
         expressions() + pair_object.first + pair_object.second + nested.value +
         table.cells + twice.value + inner.value + holder.count + level +
         (make_pair != 0) + (make_maker != 0) + (table_makers[0] != 0) +
         (first_twice != 0) + (second_twice != 0) + (make_level != 0) +
         (holder.make_inner != 0) - 79;
}
