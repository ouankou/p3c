// A task of a member function can run after that function has returned.  It
// keeps the object, not the address of a local pointer to it.
#include <cstdio>
#include <cstring>
#include <omp.h>

static void overwrite_stack() {
  volatile char bytes[4096];
  std::memset(const_cast<char *>(bytes), 0x5a, sizeof bytes);
}

struct Counter {
  int n = 0;
  int size() const { return 2; }

  void add(int k) {
#pragma omp task firstprivate(k)
    {
#pragma omp atomic
      n += k;
#pragma omp task
      {
        int more = size();
#pragma omp atomic
        n += k * more;
      }
    }
  }

  int in_region() {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    {
#pragma omp single
      {
#pragma omp task shared(sum)
#pragma omp atomic
        sum += n;
      }
      sum += size();
    }
    return sum;
  }
};

static void add_by_reference(int &r) {
#pragma omp task shared(r)
  {
#pragma omp task shared(r)
    {
#pragma omp atomic
      r += 1;
    }
  }
}

int main() {
  omp_set_dynamic(0);
  Counter counter;
  int count = 0;
#pragma omp parallel num_threads(4) shared(counter, count)
#pragma omp single
  {
#pragma omp taskgroup
    for (int i = 0; i < 200; i++) {
      counter.add(i);
      add_by_reference(count);
      overwrite_stack();
    }
  }
  std::printf("%d %d %d\n", counter.n, count, counter.in_region());
  return 0;
}
