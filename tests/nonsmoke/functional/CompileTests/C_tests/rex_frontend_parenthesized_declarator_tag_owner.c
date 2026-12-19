/* A declarator owns the tag that its declaration specifiers define, also
   when parentheses wrap a layer of the declarator. */

struct Pair {
  int first, second;
} (*pair_rows)[2];
struct Plain {
  int value;
}(plain);
struct Deep {
  int value;
} *(*deep);
enum Color { RED, GREEN }(color) = GREEN;

typedef struct Row {
  int cells[2];
} (*RowPointer)[3];

struct Holder {
  struct Inner {
    int value;
  } (*inner)[2];
  struct Single {
    int value;
  }(single);
};

struct Grouped {
  int value;
} (*grouped_rows)[2], (grouped);

int block_scope(void) {
  struct Local {
    int value;
  }(*rows)[2] = 0, (local) = {1};
  return local.value - 1 + (rows != 0);
}

int main(void) {
  struct Pair pair = {1, 2};
  struct Inner inner = {3};
  struct Single single = {4};
  struct Holder holder = {0, {5}};
  RowPointer rows = 0;
  plain.value = 6;
  grouped.value = 7;
  deep = 0;
  return pair.first + pair.second + inner.value + single.value +
         holder.single.value + plain.value + grouped.value + color +
         block_scope() + (rows != 0) + (pair_rows != 0) + (grouped_rows != 0) -
         29;
}
