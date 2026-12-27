// The masked, master and scope constructs, and their combinations with parallel
#include <omp.h>
#include <stdio.h>
#include <vector>

static void filters() {
  int who = -1, count = 0;
#pragma omp parallel num_threads(3)
  {
#pragma omp masked filter(2)
    who = omp_get_thread_num();
#pragma omp barrier
#pragma omp masked filter(omp_get_thread_num() < 2 ? omp_get_thread_num() : 0)
#pragma omp atomic
    count++;
#pragma omp barrier
#pragma omp master
    count += 10;
#pragma omp barrier
#pragma omp masked
    {
      count += 100;
    }
  }
  printf("filters %d %d\n", who, count);
}

static void combined() {
  int value = 3, who = -1, sum = 0;
#pragma omp parallel masked filter(1) num_threads(2) firstprivate(value)
  {
    value += 1;
    who = value * 10 + omp_get_thread_num();
  }
#pragma omp parallel master num_threads(2) reduction(+ : sum)
  sum += 5;
  if (sum)
#pragma omp parallel masked num_threads(2)
    sum++;
  printf("combined %d %d %d\n", value, who, sum);
}

static void tasks() {
  int sum = 0;
#pragma omp parallel num_threads(2)
#pragma omp masked
  {
    for (int i = 0; i < 5; i++)
#pragma omp task firstprivate(i) shared(sum)
#pragma omp atomic
      sum += i;
#pragma omp taskwait
  }
#pragma omp parallel masked num_threads(2)
#pragma omp task
  sum += 100;
  printf("tasks %d\n", sum);
}

static void scopes() {
  int sum = 0, mine = 7, seen[4] = {0}, visits = 0;
#pragma omp parallel num_threads(4)
  {
#pragma omp scope private(mine) reduction(+ : sum, seen)
    {
      mine = omp_get_thread_num();
      sum += mine;
      seen[mine] = 1;
    }
    // The scope construct ends with a barrier.
#pragma omp single
    printf("scopes %d %d %d %d %d\n", sum, seen[0], seen[1], seen[2], seen[3]);
#pragma omp scope nowait
    {
#pragma omp atomic
      visits++;
    }
  }
  printf("visits %d %d\n", visits, mine);
}

struct Counter {
  int total = 0;
  std::vector<int> items{1, 2};

  void run() {
#pragma omp parallel num_threads(2)
#pragma omp scope reduction(+ : total)
    {
      std::vector<int> copy(items);
      copy.push_back(3);
      total += (int)copy.size();
    }
#pragma omp parallel masked num_threads(2) firstprivate(items)
    {
      items.push_back(3);
      total += (int)items.size();
    }
  }
};

template <class T> static T twice(T value) {
  T sum = 0;
#pragma omp parallel num_threads(2)
#pragma omp scope reduction(+ : sum)
  sum += value;
#pragma omp parallel masked num_threads(2)
  sum += 1;
  return sum;
}

int main() {
  filters();
  combined();
  tasks();
  scopes();
  Counter counter;
  counter.run();
  printf("members %d %d\n", counter.total, (int)counter.items.size());
  printf("templates %d %g\n", twice(4), twice(1.5));
  return 0;
}
