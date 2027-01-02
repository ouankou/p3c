// Statements inside of an expression whose value is assigned

struct rex_item {
  int value;
};

int main(void) {
  int first = 1, second = 2, third = 0, n = 3;
  int list[2] = {8, 9};
  int target = 6, *address = &target;
  struct rex_item item = {4};
#pragma rose_outline
  {
    first = ({ n + 1; });
    second += ({
      int v = n;
      v += 2;
      v;
    });
    list[1] = ({
      third = 3;
      n * 3;
    });
    item.value = ({
      int sum = 0;
      for (int i = 0; i < 4; i++)
        sum += i;
      sum;
    });
    if (n > 2)
      *address = ({ ({ n * 5; }); });
  }
  return first != 4 || second != 7 || third != 3 || list[0] != 8 ||
         list[1] != 9 || item.value != 6 || target != 15;
}
