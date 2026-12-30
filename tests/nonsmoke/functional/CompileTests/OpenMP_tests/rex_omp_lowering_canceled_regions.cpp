#include <cstdio>
#include <omp.h>
#include <stdexcept>
#include <vector>

// Clang's program can hang here: LLVM's runtime misses the cancellation of a
// region that follows a barrier, and does not release the buffer of a canceled
// loop.  So this program checks its results itself.
static void check(const char *name, int value, int expected) {
  if (value != expected)
    std::printf("%s: %d instead of %d\n", name, value, expected);
}

struct tracked {
  static int alive;
  int value;
  tracked(int value = 0) : value(value) {
#pragma omp atomic
    ++alive;
  }
  tracked(const tracked &other) : value(other.value) {
#pragma omp atomic
    ++alive;
  }
  ~tracked() {
#pragma omp atomic
    --alive;
  }
};

int tracked::alive = 0;

static int with_exceptions(int size) {
  const std::exception *ex = nullptr;
  int phases = 0;
#pragma omp parallel shared(ex) num_threads(4)
  {
#pragma omp for
    for (int i = 0; i < size; i++) {
      try {
        if (i % 7 == 3)
          throw std::runtime_error("found");
      } catch (const std::exception &e) {
#pragma omp atomic write
        ex = &e;
#pragma omp cancel for
      }
    }
    if (ex) {
#pragma omp cancel parallel
    }
#pragma omp atomic
    phases++;
#pragma omp barrier
#pragma omp atomic
    phases += 10;
  }
  return phases;
}

template <typename T>
static int find(const std::vector<T> &values, T wanted, int &late) {
  int position = -1;
#pragma omp parallel num_threads(4)
  {
    tracked own(1);
#pragma omp for schedule(dynamic, 4)
    for (int i = 0; i < static_cast<int>(values.size()); i++) {
#pragma omp cancellation point for
      tracked copy = own;
      if (values[i] == wanted) {
        tracked another(copy);
#pragma omp critical
        position = i;
#pragma omp cancel for
        position = -2;
      }
    }
#pragma omp cancel parallel if (position >= 0)
    tracked last(2);
#pragma omp atomic
    late += last.value;
  }
  return position;
}

struct node {
  node *left, *right;
  int value;
};

static void search(node *root, int value, node *&found) {
  if (root == nullptr)
    return;
  if (root->value == value) {
#pragma omp critical
    found = root;
    return;
  }
  for (node *next : {root->left, root->right}) {
#pragma omp task shared(found)
    {
      tracked own(value);
      search(next, own.value, found);
      node *result;
#pragma omp critical
      result = found;
      if (result != nullptr) {
#pragma omp cancel taskgroup
      }
    }
  }
#pragma omp taskwait
}

static int in_tasks(int value) {
  std::vector<node> nodes(127);
  for (int i = 0; i < 127; i++)
    nodes[i] = {2 * i + 1 < 127 ? &nodes[2 * i + 1] : nullptr,
                2 * i + 2 < 127 ? &nodes[2 * i + 2] : nullptr, i};
  node *found = nullptr;
#pragma omp parallel num_threads(4)
#pragma omp single
#pragma omp taskgroup
  search(&nodes[0], value, found);
  return found != nullptr ? found->value : -1;
}

static int many_loops() {
  int late = 0, all = 0;
#pragma omp parallel num_threads(4)
  for (int k = 0; k < 12; k++) {
#pragma omp for schedule(dynamic, 2)
    for (int i = 0; i < 100; i++) {
#pragma omp cancel for
#pragma omp atomic
      late++;
    }
#pragma omp for schedule(guided)
    for (int i = 0; i < 100; i++) {
#pragma omp cancel for if (i < 0)
#pragma omp atomic
      all++;
    }
  }
  return late * 10000 + all;
}

// Some constructs contain a barrier at which no thread may leave.
static int barriers_in_constructs(int when) {
  int x = 5, k = 0, sum = 0, passed = 0;
#pragma omp parallel num_threads(4)
  {
    const int id = omp_get_thread_num();
    int seen = 0;
#pragma omp cancel parallel if (when == 0 && id == 2)
#pragma omp for firstprivate(x) lastprivate(x) reduction(+ : sum)
    for (int i = 0; i < 40; i++) {
      sum += x;
      x = 5;
    }
#pragma omp atomic
    passed++;
#pragma omp cancel parallel if (when == 1 && id == 1)
#pragma omp single copyprivate(seen)
    seen = 7;
#pragma omp atomic
    passed += seen;
#pragma omp for linear(k : 2)
    for (int i = 0; i < 40; i++)
      k = 2 * i;
#pragma omp sections
    {
#pragma omp section
#pragma omp atomic
      passed += 100;
#pragma omp section
      {
      }
    }
#pragma omp cancellation point parallel
  }
  return passed;
}

// The runtime needs all threads for such loops, also after the region.
static int loops_with_all_threads(bool cancels) {
  int late = 0, sum = 0;
#pragma omp parallel num_threads(3)
  {
#pragma omp cancel parallel if (cancels && omp_get_thread_num() == 1)
    for (int loop = 0; loop < 10; loop++) {
#pragma omp for schedule(dynamic) nowait
      for (long i = 0; i < 20; i++) {
#pragma omp atomic
        late++;
      }
#pragma omp for schedule(guided, 2) nowait
      for (int i = 20; i > 0; i--) {
#pragma omp atomic
        late++;
      }
    }
#pragma omp for schedule(static, 1) ordered
    for (int i = 0; i < 20; i++) {
#pragma omp ordered
      late++;
    }
#pragma omp cancellation point parallel
    if (cancels)
      late = 1000;
  }
#pragma omp parallel for num_threads(3) schedule(dynamic) reduction(+ : sum)
  for (long i = 0; i < 100; i++)
    sum += static_cast<int>(i);
  // The number of iterations that a canceled region still runs is not known.
  if (cancels && late <= 420)
    late = 0;
  return late * 10000 + sum;
}

static void next(int &state, int number) {
  int value;
#pragma omp atomic read
  value = state;
  value = (value * 5 + number) % 1013;
#pragma omp atomic write
  state = value;
}

// The iterations wait for earlier ones.  Those of a thread that has left the
// region count as done.
static int loops_with_dependences(int size, int canceling_thread) {
  int states[10] = {}, all = 0;
#pragma omp parallel num_threads(3)
  {
#pragma omp cancel parallel if (omp_get_thread_num() == canceling_thread)
    for (int loop = 0; loop < 10; loop++) {
#pragma omp for ordered(1) schedule(static, 1) nowait
      for (int i = 0; i < size; i++) {
#pragma omp ordered depend(sink : i - 1)
        next(states[loop], i);
#pragma omp ordered depend(source)
      }
    }
#pragma omp for ordered(2) nowait
    for (long i = size; i > 0; i -= 2)
      for (int j = 0; j < 4; j++) {
#pragma omp ordered depend(sink : i, j - 1) depend(sink : i + 2, j + 3)
        next(states[0], j);
#pragma omp ordered depend(source)
      }
    // The distance of the bounds is larger than the largest signed number.
    const long long far = 6000000000000000000, step = 1000000000000000000;
#pragma omp for ordered(1) schedule(static, 1) nowait
    for (long long i = -far; i <= far; i += step) {
#pragma omp ordered depend(sink : i - step)
      next(states[2], static_cast<int>(i / step) + 6);
#pragma omp ordered depend(source)
    }
#pragma omp for ordered(1) schedule(dynamic) nowait
    for (long long i = far; i > -far; i -= step) {
#pragma omp ordered depend(sink : i + step)
      next(states[3], static_cast<int>(i / step) + 6);
#pragma omp ordered depend(source)
    }
#pragma omp for collapse(2) ordered(3) schedule(dynamic)
    for (int i = 0; i < size; i++)
      for (long j = 0; j < 3; j++)
        for (int k = 0; k < 6; k += 2) {
#pragma omp ordered depend(sink : i, j, k - 2) depend(sink : i, j - 1, k + 4)  \
    depend(sink : i - 1, j + 2, k + 4)
          next(states[1], k);
#pragma omp ordered depend(source)
        }
  }
  for (int state : states)
    all = (all * 11 + state) % 10007;
  return all;
}

static void wait_for(int &flag) {
  int is_set = 0;
  while (is_set == 0) {
#pragma omp atomic read
    is_set = flag;
  }
}

static void set(int &flag) {
#pragma omp atomic write
  flag = 1;
}

static void loop_that_sets(int &flag) {
#pragma omp for schedule(dynamic) nowait
  for (int i = 0; i < 4; i++)
    set(flag);
}

// A thread runs the next construct while another one is still in the one ahead
// of it.
static int without_waiting(bool cancels) {
  int flags[3] = {0, 0, 0}, sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  if (omp_get_num_threads() == 2) {
    int value = 0;
#pragma omp for schedule(static, 1) nowait
    for (int i = 0; i < 2; i++)
      if (i == 0)
        wait_for(flags[0]);
#pragma omp for schedule(dynamic) nowait
    for (int i = 0; i < 4; i++)
      set(flags[0]);
#pragma omp for schedule(static, 1) nowait
    for (int i = 0; i < 2; i++)
      if (i == 0)
        wait_for(flags[1]);
    loop_that_sets(flags[1]);
#pragma omp for schedule(static, 1) nowait
    for (int i = 0; i < 2; i++)
      if (i == 0)
        wait_for(flags[2]);
#pragma omp single copyprivate(value)
    {
      set(flags[2]);
      value = 5;
    }
    sum += value;
#pragma omp cancel parallel if (cancels)
    sum += value;
  } else {
    sum += 10;
  }
  return sum;
}

static int without_barrier(int threads) {
  int late = 0;
#pragma omp parallel num_threads(threads) if (threads > 1)
  if (omp_get_thread_num() == omp_get_num_threads() - 1) {
#pragma omp cancel parallel
#pragma omp atomic
    late++;
  }
  return late;
}

static int nested() {
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
#pragma omp parallel num_threads(2) reduction(+ : sum) if (0)
    {
      sum += 1;
#pragma omp cancel parallel
      sum += 100;
    }
#pragma omp for
    for (int i = 0; i < 2; i++)
      sum += 10;
#pragma omp cancellation point parallel
    sum += 5;
  }
  return sum;
}

// The barriers of these functions belong to the region that calls them.  The
// threads leave a canceled region when none of them is in such a function.
static void wait_in_function(int count) {
  for (int i = 0; i < count; i++) {
#pragma omp barrier
  }
}

static int last = 0, k = 0, ordered = 0;

static int work_in_function(int start) {
  int value = 0;
#pragma omp for firstprivate(last) lastprivate(last)
  for (int i = 0; i < 8; i++)
    last = i;
#pragma omp for schedule(dynamic)
  for (int i = 0; i < 8; i++) {
#pragma omp cancel for
  }
#pragma omp for linear(k)
  for (int i = 0; i < 8; i++)
    k = i;
#pragma omp for schedule(static, 1) ordered
  for (long i = 0; i < 8; i++) {
#pragma omp ordered
    ordered += static_cast<int>(i);
  }
#pragma omp sections
  {
#pragma omp section
    {
#pragma omp cancel sections
    }
  }
#pragma omp single copyprivate(value)
  value = start;
#pragma omp scope
  value++;
#pragma omp single
  value++;
  return value;
}

template <typename Function>
static int call_functions(int when, Function function) {
  int late = 0;
#pragma omp parallel num_threads(3) shared(late)
  {
    const int id = omp_get_thread_num();
    if (when == 0 && id == 1) {
#pragma omp cancel parallel
    }
    function();
#pragma omp atomic
    late++;
#pragma omp cancel parallel if (when == 1 && id == 2)
    function();
#pragma omp atomic
    late += 10;
#pragma omp barrier
#pragma omp atomic
    late += 100;
  }
  return late;
}

static void in_functions() {
  for (int count = 0; count < 4; count++) {
    const auto wait = [count] { wait_in_function(count); };
    // Without a barrier, only the last addition is certain to be too late.
    check("barriers in a function", call_functions(0, wait) / 100, 0);
    check("barriers in a function", call_functions(1, wait) / 100, 0);
    check("barriers in a function", call_functions(2, wait), 333);
  }
  int wrong = 0;
  const auto work = [&wrong] {
    const int value = work_in_function(5);
    if (value != 6 && value != 7) {
#pragma omp atomic
      wrong++;
    }
  };
  check("work in a function", call_functions(0, work) / 100, 0);
  check("work in a function", call_functions(1, work) / 100, 0);
  check("work in a function", call_functions(2, work), 333);
  check("copied value", wrong, 0);
  const auto wait = [] {
#pragma omp barrier
#pragma omp barrier
  };
  check("barriers in a lambda", call_functions(0, wait) / 100, 0);
  check("barriers in a lambda", call_functions(2, wait), 333);
  int value = ordered = 0;
#pragma omp parallel num_threads(3) reduction(max : value)
  value = work_in_function(5);
  check("copied value", value, 7);
  check("last values", last * 10 + k, 77);
  check("ordered", ordered, 28);
  // The function's barriers belong to the inner region.
  int inner = 0;
#pragma omp parallel num_threads(2) shared(inner)
  {
#pragma omp parallel num_threads(1) shared(inner)
    {
      wait_in_function(2);
#pragma omp atomic
      inner++;
    }
#pragma omp cancel parallel
  }
  check("inner region", inner, 2);
}

// Directives without a block between them
static int nested_directly() {
  int early = 0, late = 0;
#pragma omp parallel num_threads(2)
#pragma omp parallel num_threads(1)
  {
#pragma omp atomic
    early++;
#pragma omp cancel parallel
#pragma omp atomic
    late++;
  }
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp taskgroup
#pragma omp task shared(early, late)
#pragma omp task shared(early, late)
  {
#pragma omp atomic
    early += 10;
#pragma omp cancel taskgroup
#pragma omp atomic
    late++;
  }
#pragma omp parallel num_threads(2)
#pragma omp for
  for (int i = 0; i < 2; i++) {
#pragma omp cancel for
#pragma omp atomic
    late++;
  }
#pragma omp parallel sections num_threads(2)
  {
#pragma omp section
#pragma omp parallel num_threads(1)
    {
#pragma omp atomic
      early += 100;
#pragma omp cancel parallel
#pragma omp atomic
      late++;
    }
  }
  return late * 1000 + early;
}

// A canceled region also cancels its tasks.
static void wait_for_cancellation() {
#pragma omp task if (0)
  for (;;) {
#pragma omp cancellation point taskgroup
  }
}

// Tasks that don't start release what they have captured.
static int waiting_tasks(int count) {
  int late = 0;
  tracked captured(3);
#pragma omp parallel num_threads(2)
  if (omp_get_thread_num() == 0) {
    for (int i = 0; i < count; i++) {
#pragma omp task firstprivate(captured) shared(late)
#pragma omp atomic
      late += captured.value;
    }
#pragma omp cancel parallel
  } else {
    wait_for_cancellation();
  }
#pragma omp parallel num_threads(1)
#pragma omp taskgroup
  for (int i = 0; i < count; i++) {
#pragma omp task firstprivate(captured, i) shared(late)
    {
      if (i == 2) {
#pragma omp cancel taskgroup
      }
#pragma omp atomic
      late += 100 * captured.value;
    }
  }
  return late;
}

// The tasks of a region in a canceled one are not a part of that.
static int tasks_of_nested_region() {
  int sum = 0;
#pragma omp parallel num_threads(2)
  if (omp_get_thread_num() == 0) {
    wait_for_cancellation();
#pragma omp parallel num_threads(1) reduction(+ : sum)
    {
#pragma omp task shared(sum)
      sum++;
#pragma omp taskwait
    }
  } else {
#pragma omp cancel parallel
  }
  return sum;
}

// A loop without a barrier at its end, where the threads look for requests
// because it copies a variable in and out
static int after_loop() {
  int value = 5, late = 0;
#pragma omp parallel num_threads(2)
  {
#pragma omp for schedule(static, 1) nowait firstprivate(value)                 \
    lastprivate(value)
    for (int i = 0; i < 2; i++) {
      value += i;
      if (i == 1)
        wait_for_cancellation();
    }
    if (omp_get_thread_num() == 0) {
#pragma omp cancel parallel
    }
#pragma omp atomic
    late++;
  }
  return late * 100 + value;
}

int main() {
  // Without this, the runtime ignores the requests.
  kmp_set_defaults("OMP_CANCELLATION=true");
  check("enabled", omp_get_cancellation(), 1);
  check("exceptions", with_exceptions(100), 0);
  check("no exceptions", with_exceptions(3), 44);
  std::vector<double> values(1000);
  for (int i = 0; i < 1000; i++)
    values[i] = i * 0.5;
  int late = 0;
  check("find", find(values, 300.0, late), 600);
  check("late", late, 0);
  check("find nothing", find(values, -1.0, late), -1);
  check("late", late, 8);
  check("tasks", in_tasks(100), 100);
  check("tasks", in_tasks(500), -1);
  check("objects", tracked::alive, 0);
  check("many loops", many_loops(), 1200);
  check("barriers", barriers_in_constructs(0), 0);
  check("barriers", barriers_in_constructs(1), 4);
  check("barriers", barriers_in_constructs(2), 132);
  for (int i = 0; i < 20; i++)
    check("canceled loops", loops_with_all_threads(true), 4950);
  check("loops", loops_with_all_threads(false), 4204950);
  check("dependences", loops_with_dependences(0, -1), 3170);
  for (int thread = 0; thread < 3; thread++) {
    loops_with_dependences(1, thread);
    check("dependences", loops_with_dependences(1, -1), 9677);
    loops_with_dependences(40, thread);
    check("dependences", loops_with_dependences(40, -1), 4278);
  }
  for (int i = 0; i < 20; i++) {
    check("without waiting", without_waiting(false), 20);
    check("without waiting", without_waiting(true), 10);
  }
  check("no barrier", without_barrier(4), 0);
  check("one thread", without_barrier(1), 0);
  check("nested", nested(), 32);
  check("nested directly", nested_directly(), 112);
  in_functions();
  check("after a loop", after_loop(), 6);
  check("waiting tasks", waiting_tasks(100), 600);
  check("objects", tracked::alive, 0);
  check("tasks of a nested region", tasks_of_nested_region(), 1);
  return 0;
}
