// Attributes of types that follow the name of a declaration.  The declaration
// ends behind them.
#define MARK __attribute__((noderef))

int value = 1;
int *first __attribute__((noderef)) = (int *)&value;
int *second MARK;
typedef int *name __attribute__((noderef));
typedef int *other_name MARK;
static name third;
extern int *fourth __attribute__((noderef)), *fifth;

struct item {
  int *member __attribute__((noderef));
  int *marked MARK;
  int number;
};

template <typename T> struct holder {
  T *member __attribute__((noderef));
  typedef T *pointer __attribute__((noderef));
  int number;
};

int count(int *pointer __attribute__((noderef)), int number) {
  int *local __attribute__((noderef)) = pointer;
  int *copy MARK = local;
  return copy != nullptr ? number : 0;
}

int main() {
  item one = {nullptr, nullptr, 3};
  holder<int> two = {nullptr, 4};
  holder<int>::pointer none = nullptr;
  if (second != nullptr || third != nullptr || none != nullptr)
    return 1;
  return count(first, one.number + two.number) == 7 ? 0 : 2;
}
