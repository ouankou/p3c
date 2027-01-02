// Macros that stand for variables of the function around a region

#define REX_COUNT count
#define REX_NESTED REX_COUNT
#define REX_LIST list
#define REX_ITEM item
#define REX_ADDRESS &count
#define REX_POINTER pointer
#define REX_SIZE sizeof(list)

struct rex_item {
  int first;
  int second;
};

int main(void) {
  int count = 3;
  int sum = 0;
  int list[3] = {1, 2, 3};
  int *pointer = list;
  struct rex_item item = {4, 5};
#pragma rose_outline
  {
    sum += REX_COUNT + REX_NESTED * 10;
    REX_COUNT += 2;
    REX_LIST[1] = REX_COUNT;
    REX_ITEM.first = REX_LIST[1] + REX_ITEM.second;
    sum += *REX_ADDRESS * 100 + REX_POINTER[2] * 1000;
    REX_POINTER++;
    sum += REX_SIZE == 3 * sizeof(int) ? 10000 : 0;
  }
  return count != 5 || list[1] != 5 || item.first != 10 ||
         pointer != list + 1 || sum != 3 + 30 + 500 + 3000 + 10000;
}
