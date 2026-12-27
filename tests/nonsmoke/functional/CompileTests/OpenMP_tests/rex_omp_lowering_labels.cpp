// Labels in regions, and in the lambdas and local classes of regions
#include <cstdio>

template <typename T> T repeat(T value) {
  T result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
  {
    T count = value;
  next:
    {
      T size = count;
      auto grow = [&size](int times) {
        next:
          if (--times > 0) {
            size += 2;
            goto next;
          }
          return size;
      };
      result += grow(3);
      if (--count > 0)
        goto next;
    }
  }
  return result;
}

struct walker {
  int total = 0;
  void walk(int n) {
#pragma omp parallel num_threads(1)
    {
      struct limiter {
        int limit(int value) {
        again:
          if (value > 3) {
            --value;
            goto again;
          }
          return value;
        }
      };
      limiter limits;
    again:
      while (n > 0) {
        total += limits.limit(n--);
        if (n % 2)
          goto again;
      }
    }
  }
};

int main() {
  walker w;
  w.walk(5);
  std::printf("%d %ld %d\n", repeat(3), repeat(4L), w.total);
}
