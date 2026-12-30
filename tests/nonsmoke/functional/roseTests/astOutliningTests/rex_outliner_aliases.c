// Blocks change variables directly and by pointers. Every way of passing the
// variables has to give the outlined function the variables themselves then.

typedef struct {
  int first, list[2];
} record;

static int *same(int *value) { return value; }

static int changes(void) {
  int number = 1, unchanged = 5, list[3] = {1, 2, 3}, grid[2][2] = {{1, 2}};
  int *pointer = list;
  double real = 1.5;
  record parts = {1, {2, 3}};
  char text[3] = "ab";
#pragma rose_outline
  {
    number += unchanged;
    list[1] = 9;
    grid[1][0] = list[1];
    pointer++;
    *pointer += 1;
    real *= 2;
    parts.first = 5;
    parts.list[1]++;
    text[0] = 'z';
  }
  return number == 6 && unchanged == 5 && list[1] == 10 && grid[1][0] == 9 &&
         pointer == list + 1 && real == 3.0 && parts.first == 5 &&
         parts.list[1] == 4 && text[0] == 'z' && text[1] == 'b';
}

static int pointers(void) {
  int direct = 1, returned = 2, later = 3, sum = 0;
  record member = {1, {2, 3}}, element = {4, {5, 6}};
  int *to_direct = &direct, *to_returned = same(&returned);
  int *to_member = &member.first, *to_element = element.list;
  int **to_pointer = &to_direct;
#pragma rose_outline
  {
    *to_direct = 10;
    sum += direct;
    *to_returned = 20;
    sum += returned;
    *to_member = 30;
    sum += member.first;
    to_element[1] = 40;
    sum += element.list[1];
    direct += 5;
    *to_direct += 1;
    *to_pointer = &later;
    *to_direct = 50;
    sum += later;
  }
  return sum == 150 && direct == 16 && returned == 20 && later == 50 &&
         member.first == 30 && element.list[1] == 40 && to_direct == &later;
}

static int arrays(void) {
  const int list[3] = {1, 2, 3}, grid[2][2] = {{1, 2}, {3, 4}};
  int sum = 0;
#pragma rose_outline
  {
    sum += sizeof list / sizeof list[0] + list[2];
    sum += sizeof grid / sizeof grid[0] + grid[1][0];
  }
  return sum == 3 + 3 + 2 + 3;
}

int main(void) { return changes() && pointers() && arrays() ? 0 : 1; }
