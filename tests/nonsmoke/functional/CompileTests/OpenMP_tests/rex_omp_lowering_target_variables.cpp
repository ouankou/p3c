// Target regions use variables of many types, first without clauses for them.
#include <cstdio>

enum color { red, green, blue };
enum class mode { off, on };
struct item {
  int value;
  int parts[2];
};
typedef const int fixed;

color shade = blue;
mode state = mode::on;
const item one = {1, {2, 3}};
const item several[2] = {{4, {5, 6}}, {7, {8, 9}}};
const int numbers[3] = {10, 11, 12};
fixed typed[2] = {13, 14};
const double reals[2][2] = {{1.5, 2.5}, {3.5, 4.5}};
volatile int noisy[2] = {18, 19};
const volatile int quiet = 20;
int values[3] = {21, 22, 23};
int (*function)(int) = nullptr;
const int *pointer = numbers;

int main() {
  constexpr int known[3] = {15, 16, 17};
  const int local_numbers[2] = {24, 25};
  const item local_item = {26, {27, 28}};
  color local_shade = green;
  int count = 0, sizes = 0, constants = 0;

  // Enumerations are scalars, so the region changes its own copies.
#pragma omp target map(tofrom : count)
  {
    count = (shade == blue) + 2 * (state == mode::on) + 4 * local_shade;
    shade = red;
    state = mode::off;
    local_shade = red;
  }
  std::printf("%d %d %d %d\n", count, shade, state == mode::on, local_shade);

#pragma omp target map(tofrom : constants)
  {
    for (int i = 0; i < 2; ++i)
      constants += one.parts[i] + several[i].value + numbers[i + 1] + typed[i] +
                   int(reals[i][1]) + known[i] + local_numbers[i] +
                   local_item.parts[i];
    constants += quiet + (function == nullptr);
  }
  std::printf("%d\n", constants);

#pragma omp target map(tofrom : sizes)
  {
    int (*all)[3] = &values;
    (*all)[1] = 29;
    noisy[1] = noisy[0] + 1;
    sizes = sizeof(values) + sizeof(known) + sizeof(local_item.parts);
  }
  std::printf("%d %d %d %d\n", sizes, values[1], noisy[0], noisy[1]);

  int mapped = 0;
#pragma omp target map(tofrom : mapped, noisy) map(to : several[1 : 1])        \
    map(to : pointer[0 : 3], one.parts) firstprivate(typed, quiet, local_item)
  {
    noisy[0] = quiet;
    mapped = several[1].parts[1] + pointer[2] + one.parts[1] + typed[1] +
             local_item.value;
  }
  std::printf("%d %d %d\n", mapped, noisy[0], noisy[1]);

#pragma omp target map(tofrom : mapped) defaultmap(tofrom : scalar)
  {
    shade = green;
    mapped = state == mode::on;
  }
  std::printf("%d %d\n", mapped, shade);
  return 0;
}
