// Blocks change variables directly, by references, by pointers and by the
// functions of an object. Every way of passing the variables has to give the
// outlined function the variables themselves then.

struct Pair {
  int first, second;
  void next() { ++first; }
  int *end() { return &second; }
};

static void set(int &value, int number) { value = number; }
static int &same(int &value) { return value; }

static bool changes() {
  int number = 1, argument = 2, unchanged = 5, list[3] = {1, 2, 3};
  double real = 1.5;
  bool flag = false;
  Pair pair{1, 2};
#pragma rose_outline
  {
    number += unchanged;
    set(argument, 7);
    list[1] = 9;
    real *= 2;
    flag = !flag;
    pair.next();
    pair.second = 6;
  }
  return number == 6 && argument == 7 && unchanged == 5 && list[1] == 9 &&
         real == 3.0 && flag && pair.first == 2 && pair.second == 6;
}

static bool references() {
  int bound = 1, returned = 2, assigned = 3, sum = 0;
  Pair member{1, 2};
  int &to_bound = bound, &to_returned = same(returned);
  int &to_assigned = (assigned = 4), &to_member = member.second;
  const int &read_only = bound;
#pragma rose_outline
  {
    to_bound = 10;
    sum += bound + read_only;
    to_returned = 20;
    sum += returned;
    to_assigned = 30;
    sum += assigned;
    to_member = 40;
    sum += member.second;
    bound += 5;
    to_bound += 1;
    sum += read_only;
  }
  return sum == 126 && bound == 16 && returned == 20 && assigned == 30 &&
         member.second == 40;
}

static bool pointers() {
  int direct = 1, chosen = 2, sum = 0;
  Pair pair{1, 2};
  const int fixed[2] = {3, 4};
  const int(&to_fixed)[2] = fixed;
  int *to_direct = &direct, *to_chosen = &(sum == 0 ? chosen : direct);
  int *to_pair = pair.end();
#pragma rose_outline
  {
    *to_direct = 10;
    sum += direct;
    *to_chosen = 20;
    sum += chosen;
    *to_pair = 30;
    sum += pair.second + to_fixed[1];
  }
  return sum == 64 && direct == 10 && chosen == 20 && pair.second == 30;
}

static bool arrays() {
  const int list[3] = {1, 2, 3};
  int sum = 0;
#pragma rose_outline
  {
    for (int value : list)
      sum += value;
    sum += sizeof list / sizeof list[0];
  }
  return sum == 9;
}

int main() {
  return changes() && references() && pointers() && arrays() ? 0 : 1;
}
