// What a reference parameter is bound to can be one variable, one of two, or
// a value without a name.

#include <utility>

struct rex_pair {
  int first = 1;
  int second = 2;
  int list[3] = {3, 4, 5};
};

struct rex_stack {
  int values[8];
  int count = 0;
  void push(int &&value) { values[count++] = value; }
  void push(const int &first, rex_pair &&pair = rex_pair()) {
    values[count++] = first + pair.second;
  }
  int sum() const {
    int result = 0;
    for (int i = 0; i < count; ++i)
      result = 2 * result + values[i];
    return result;
  }
};

static int rex_change(int &value, int &&step = 3 * 2) { return value += step; }
template <typename T> int rex_take(T &&value) { return sizeof(value) + value; }

static void rex_release(int *&&pointer) { delete pointer; }

int main() {
  int sum = 0, one = 1, two = 2, three = 3;
  const int fixed = 4;
  const bool flag = one < two;
  rex_pair pair, other;
  rex_stack stack;
#pragma rose_outline
  {
    stack.push(one * two);
    stack.push(fixed + 1);
    stack.push(flag && one == two);
    stack.push(two);
    stack.push(sizeof(int));
    sum += rex_change(three, one % two);
    sum += rex_take(-one) + rex_take(flag ? 5 : two);
    rex_release(new int(one * 2));
  }
#pragma rose_outline
  {
    rex_change(flag ? one : two, 1);
    rex_change((three++, two), 2);
    rex_change(three -= 1, 3);
    rex_change((flag ? pair : other).first, 4);
    rex_change((flag ? pair.list : other.list)[1], 5);
    rex_change(*(2 + pair.list), 6);
    std::swap(flag ? pair.second : one, other.second);
    *(flag ? &other.first : &one) = 9;
    (one = 7) += two;
  }
  const bool values = sum == 16 && one == 11 && two == 4 && three == 7;
  const bool pairs = pair.first == 5 && pair.second == 2 && pair.list[1] == 9 &&
                     pair.list[2] == 11 && other.first == 9 &&
                     other.second == 2;
  return values && pairs && stack.sum() == 84 ? 0 : 1;
}
