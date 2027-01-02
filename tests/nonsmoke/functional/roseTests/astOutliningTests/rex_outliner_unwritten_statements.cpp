// Loops over ranges, handlers and labels have statements in the AST that the
// source doesn't write. With written headers each changed statement needs a
// file, so these belong to the file of the statement around them.
#include "rex_outliner_unwritten_statements.h"

static int overArray() {
  int numbers[] = {1, 2, 3};
  int sum = 0;
#pragma rose_outline
  {
    for (int &number : numbers)
      number *= 2;
    for (auto number : numbers)
      sum += number;
  }
  return sum;
}

static int overObject(Numbers<long> numbers) {
  const int factors[] = {1, 10};
  int sum = 0;
#pragma rose_outline
  {
    for (const long &number : numbers)
      for (int factor : factors)
        sum += number * factor;
  }
  return sum;
}

static int handlers(int number) {
  int result = 0;
#pragma rose_outline
  {
    try {
      if (number < 0)
        throw number;
      if (number == 0)
        throw 'a';
      result = number;
    } catch (int value) {
      result = -value;
    } catch (...) {
      result = 100;
    }
  }
  return result;
}

static int labels(int number) {
  int result = 0;
#pragma rose_outline
  {
    for (;;) {
      switch (number) {
      case 0:
        result += 1;
        break;
      case 1:
      default:
        result += 10;
      }
      if (--number < 0)
        break;
    }
    if (result > 20)
      goto large;
    result = -result;
  large:
    result++;
  }
  return result;
}

int main() {
  Numbers<int> numbers = {{1, 2, 3}};
  if (overArray() != 12 || overObject({{1, 2, 3}}) != 66)
    return 1;
  if (handlers(5) != 5 || handlers(-7) != 7 || handlers(0) != 100)
    return 2;
  if (labels(0) != 0 || labels(2) != 22)
    return 3;
  return inHeader(numbers) == 12 ? 0 : 4;
}
