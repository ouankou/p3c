/* The parameters of a kernel have types that the namespace or class around its
   region declares. */
#include <cstdio>

namespace shapes {
const int size = 8;
typedef double real;
struct scale {
  real factor;
  int offset;
};
enum class mode { plain, doubled };

real sum(scale by, mode how) {
  real values[size], total = 0;
  for (int i = 0; i < size; i++)
    values[i] = i;
#pragma omp target teams distribute parallel for map(tofrom : values)          \
    firstprivate(by, how)
  for (int i = 0; i < size; i++)
    values[i] = values[i] * by.factor + (how == mode::doubled ? 2 : 1);
#pragma omp target teams distribute parallel for map(to : values)              \
    map(tofrom : total) reduction(+ : total)
  for (int i = 0; i < size; i++)
    total += values[i];
  return total;
}
} // namespace shapes

class table {
public:
  struct entry {
    int key;
  };
  typedef entry row[4];

  int fill(int first) {
    row entries;
    entry start = {first};
#pragma omp target teams distribute parallel for map(from : entries)           \
    firstprivate(start)
    for (int i = 0; i < 4; i++)
      entries[i].key = start.key + i;
    return entries[0].key * 10 + entries[3].key;
  }
};

int main() {
  shapes::scale by = {0.5, 3};
  std::printf("%g\n", shapes::sum(by, shapes::mode::doubled));
  std::printf("%d\n", table().fill(5));
  return 0;
}
