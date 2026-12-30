#include <omp.h>
#include <stdio.h>

// Canceled loops, sections and taskgroups.  Every loop has a region of its own,
// since Clang's program can hang if a barrier precedes a cancellation.  Loops
// that the runtime schedules are in rex_omp_lowering_canceled_regions.cpp.
static int in_static_loop(int found) {
  int late = 0, done = 0;
#pragma omp parallel num_threads(4)
  {
#pragma omp for
    for (int i = 0; i < 400; i++) {
      if (i % 100 == found) {
#pragma omp cancel for
      }
      if (i % 100 > found) {
#pragma omp atomic
        late++;
      }
    }
#pragma omp atomic
    done++;
  }
  return late * 10 + done;
}

static int in_loop_with_chunks(int limit) {
  int late = 0;
#pragma omp parallel num_threads(4)
#pragma omp for schedule(static, 3)
  for (int i = 0; i < 400; i++) {
#pragma omp cancel for if (i >= limit)
#pragma omp atomic
    late++;
  }
  return late;
}

static int in_combined(void) {
  int late = 0;
#pragma omp parallel for num_threads(3) reduction(+ : late)
  for (int i = 0; i < 90; i++) {
    int k = 0;
    while (1) {
      if (k++ == 2) {
#pragma omp cancel for
      }
      if (k > 5)
        break;
    }
    late++;
  }
#pragma omp parallel sections num_threads(2) shared(late)
  {
#pragma omp section
    {
#pragma omp cancel sections
#pragma omp atomic
      late++;
    }
#pragma omp section
    {
#pragma omp cancel sections
#pragma omp atomic
      late++;
    }
  }
  return late;
}

static int in_tasks(void) {
  int late = 0, started = 0;
#pragma omp parallel num_threads(4)
#pragma omp single
  {
#pragma omp taskgroup
    for (int i = 0; i < 20; i++) {
#pragma omp task shared(late, started) firstprivate(i)
      {
#pragma omp atomic
        started++;
#pragma omp cancel taskgroup if (i >= 0)
#pragma omp atomic
        late++;
      }
    }
#pragma omp taskgroup
    for (int i = 0; i < 20; i++) {
#pragma omp task shared(started)
      {
#pragma omp cancellation point taskgroup
#pragma omp atomic
        started += 100;
      }
    }
#pragma omp taskloop shared(late) grainsize(5)
    for (int i = 0; i < 20; i++) {
#pragma omp cancel taskgroup
#pragma omp atomic
      late++;
    }
  }
  return late * 10 + (started > 2000 && started <= 2020);
}

int main(void) {
  // Without this, the runtime ignores the requests.
  kmp_set_defaults("OMP_CANCELLATION=true");
  printf("%d\n", omp_get_cancellation());
  printf("%d %d\n", in_static_loop(3), in_static_loop(99));
  printf("%d %d\n", in_loop_with_chunks(0), in_loop_with_chunks(400));
  printf("%d\n", in_combined());
  printf("%d\n", in_tasks());
  return 0;
}
