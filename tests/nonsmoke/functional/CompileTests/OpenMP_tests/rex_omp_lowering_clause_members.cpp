// Clauses that name members of the class in member functions
#include <cstdio>

struct base {
  int inherited = 4;
};

struct counter : base {
  int total = 5;
  double last = 0;
  int v[4] = {1, 2, 3, 4};
  int n = 2;

  void loops(int count) {
#pragma omp parallel for num_threads(2) reduction(+ : total) lastprivate(last)
    for (int i = 0; i < count; i++) {
      total += i;
      this->last = i * 0.5;
    }
#pragma omp parallel for num_threads(2) reduction(+ : v[0 : n])                \
    reduction(max : last) firstprivate(n)
    for (int i = 0; i < 10; ++i) {
      v[i % n] += i;
      last = last > i ? last : i;
    }
#pragma omp parallel num_threads(2)
#pragma omp for linear(total : 2) schedule(static)
    for (int i = 0; i < 4; ++i) {
      total += 2;
      v[i] += 1;
    }
  }

  int copies(counter &other) {
    int r = 0;
#pragma omp parallel num_threads(2) firstprivate(total, inherited)             \
    reduction(+ : r)
    {
      total += 1;
      inherited += 2;
      r += total + this->inherited;
#pragma omp single
      other.total = 7;
    }
    if (r > 0)
#pragma omp parallel num_threads(2) private(total, last) firstprivate(n)
      total = 9;
    return r;
  }

  void sections() {
#pragma omp parallel sections num_threads(2) lastprivate(inherited)            \
    reduction(* : total)
    {
#pragma omp section
      {
        inherited = 1;
        total *= 2;
      }
#pragma omp section
      {
        inherited = 8;
        total *= 3;
      }
    }
  }

  // The task has its own copy of the thread's copy.
  int task_in_region() {
    int r = 0;
#pragma omp parallel num_threads(2) firstprivate(total) reduction(+ : r)
    {
#pragma omp single
      {
#pragma omp task
        total += 100;
#pragma omp taskwait
      }
      r += total;
    }
    return r;
  }

  // The innermost region that names the member decides if a task shares it.
  int shared_in_region() {
    int r = 0;
#pragma omp parallel num_threads(2) shared(total)
#pragma omp single
#pragma omp task default(none)
    total += 3;
#pragma omp parallel num_threads(2) firstprivate(total) reduction(+ : r)
    {
#pragma omp parallel num_threads(2) shared(total)
#pragma omp single
#pragma omp task
      total += 10;
      r += total;
    }
    return r;
  }

  // The clause means the member of this object only.
  int other_object(counter &other) {
    int r = 0;
#pragma omp parallel num_threads(2) private(total) shared(other)               \
    reduction(+ : r)
    {
      total = 1;
#pragma omp single
#pragma omp task default(none) shared(other)
      other.total = other.n = 30;
      r += total;
    }
    return r + other.total;
  }

  // Clauses can use members of other objects, and a cast names the original.
  int other_clauses(counter &other) {
    int r = 0;
#pragma omp parallel private(n, total) shared(other) reduction(+ : r)          \
    num_threads(other.n) if (other.total > 0)
    {
      n = total = 1;
#pragma omp single
      {
#pragma omp task depend(out : other.total) shared(other)
        other.total = 5;
#pragma omp task depend(inout : other.total) shared(other)
        other.total *= 3;
#pragma omp taskwait
        static_cast<counter *>(this)->total += 2;
      }
      r += n + total;
    }
    return 100 * r + total + other.total;
  }

  void print(const char *name) const {
    std::printf("%s %d %d %g", name, inherited, total, last);
    std::printf(" %d %d %d %d\n", v[0], v[1], v[2], v[3]);
  }
};

int made, copied, gone;

struct traced {
  traced() {
#pragma omp atomic
    made++;
  }
  traced(const traced &) {
#pragma omp atomic
    copied++;
  }
  ~traced() {
#pragma omp atomic
    gone++;
  }
};

struct traced_base {
  traced inherited;
};

// The region does not use the copies, but they exist.
struct unused : traced_base {
  traced member;
  int total = 5;
  double last = 1;
  int array[3] = {1, 2, 3};
  void copies() {
#pragma omp parallel num_threads(2) firstprivate(member) private(inherited)
    ;
#pragma omp parallel for num_threads(2) reduction(+ : total) firstprivate(last)
    for (int i = 0; i < 4; ++i)
      ;
  }
  void constant() const {
#pragma omp parallel num_threads(2) firstprivate(member, last, array)
    ;
  }
};

template <typename T> class accumulator {
  T sum = 0;
  mutable int hits = 0;

public:
  T add(int n) {
#pragma omp parallel num_threads(2)
    {
#pragma omp for reduction(+ : sum)
      for (int i = 0; i < n; i++)
        sum += T(i);
#pragma omp single
      {
        sum += 1;
#pragma omp task firstprivate(sum)
        {
          sum += 5;
          hits = int(sum);
        }
      }
    }
    return sum;
  }

  int count() const {
    int r = 0;
#pragma omp parallel num_threads(2) firstprivate(hits) reduction(+ : r)
    {
      hits += 1;
      r += hits;
    }
    return r;
  }
};

int main() {
  counter a, b;
  a.loops(10);
  a.print("loops");
  std::printf("copies %d", a.copies(b));
  std::printf(" %d\n", b.total);
  a.sections();
  a.print("sections");
  std::printf("task %d\n", a.task_in_region());
  std::printf("shared %d", b.shared_in_region());
  std::printf(" %d\n", b.total);
  std::printf("other %d", a.other_object(b));
  counter e, f;
  std::printf(" %d %d\n", e.other_clauses(f), e.total);
  {
    unused u;
    u.copies();
    u.constant();
    std::printf("unused %d %g\n", u.total, u.last);
  }
  std::printf("traced %d %d %d\n", made, copied, gone);
  accumulator<int> c;
  accumulator<double> d;
  std::printf("template %d", c.add(10));
  std::printf(" %g", d.add(5));
  std::printf(" %d %d\n", c.count(), d.count());
}
