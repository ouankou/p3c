#include "rex_kmp.h"
#include "rex_llvm.h"

#include "libxomp.h"

#include "ROSE_ABORT.h"

#include <assert.h>
#include <limits.h>
#include <sched.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int omp_get_num_teams(void);
extern int omp_get_num_threads(void);
extern int omp_get_thread_num(void);
extern int omp_get_cancellation(void);
extern int omp_get_level(void);

void XOMP_static_even_divide(long start, long orig_size, int chunk_count,
                             int chunk_id, long *chunk_offset,
                             long *chunk_size) {
  assert(orig_size > 0);
  assert(chunk_count > 0);
  assert(chunk_id >= 0);
  long size = orig_size / chunk_count;
  long offset = start + size * chunk_id;
  long remainder = orig_size % chunk_count;
  if (chunk_id < remainder) {
    size++;
  }

  if (chunk_id >= remainder)
    offset += remainder;
  else
    offset += chunk_id;

  *chunk_offset = offset;
  *chunk_size = size;
}

typedef int (*rex_kmp_routine_entry_t)(int, void *);

typedef union rex_kmp_cmplrdata {
  int priority;
  rex_kmp_routine_entry_t destructors;
} rex_kmp_cmplrdata_t;

typedef struct rex_kmp_task {
  void *shareds;
  rex_kmp_routine_entry_t routine;
  int part_id;
  rex_kmp_cmplrdata_t data1;
  rex_kmp_cmplrdata_t data2;
} rex_kmp_task_t;

typedef struct rex_task_payload {
  void (*runner)(void *);
  void *runner_data;
  void (*cleanup)(void *);
  void *cleanup_data;
} rex_task_payload_t;

// What the runtime reads about a dependence.  It compares addresses only.
typedef struct rex_kmp_depend_info {
  intptr_t address;
  size_t length;
  unsigned char kind;
} rex_kmp_depend_info_t;

typedef struct rex_dependences {
  int count;
  int capacity;
  rex_kmp_depend_info_t items[];
} rex_dependences_t;

void rex_omp_add_dependence(void **dependences, const void *address, int kind) {
  rex_dependences_t *list = (rex_dependences_t *)*dependences;
  if (list == NULL || list->count == list->capacity) {
    const int count = list == NULL ? 0 : list->count;
    const int capacity = count == 0 ? 4 : 2 * count;
    list = (rex_dependences_t *)realloc(
        list, sizeof(*list) + (size_t)capacity * sizeof(list->items[0]));
    if (list == NULL) {
      fprintf(stderr, "REX OpenMP lowering: dependence allocation failed\n");
      ROSE_ABORT();
    }
    list->count = count;
    list->capacity = capacity;
    *dependences = list;
  }
  rex_kmp_depend_info_t *item = &list->items[list->count++];
  item->address = (intptr_t)address;
  item->length = 0;
  item->kind = (unsigned char)kind;
}

void rex_omp_wait_for_dependences(void *dependences) {
  rex_dependences_t *list = (rex_dependences_t *)dependences;
  if (list == NULL)
    return;
  __kmpc_omp_wait_deps(NULL, __kmpc_global_thread_num(NULL), list->count,
                       list->items, 0, NULL);
  free(list);
}

void rex_omp_error(const char *source, int is_fatal, const char *message) {
  ident_t position = {.psource = source};
  __kmpc_error(&position, is_fatal ? 2 : 1, message);
}

static unsigned long long rex_count_iterations(long long lower, long long upper,
                                               long long stride,
                                               int is_increasing,
                                               int is_unsigned) {
  if (is_unsigned) {
    /* This moves the unsigned values in their order onto the signed ones. */
    lower ^= LLONG_MIN;
    upper ^= LLONG_MIN;
  }
  const long long smallest = is_increasing ? lower : upper;
  const long long largest = is_increasing ? upper : lower;
  unsigned long long step = stride;
  if (!is_increasing)
    step = 0 - step;
  return smallest > largest
             ? 0
             : ((unsigned long long)largest - smallest) / step + 1;
}

long long rex_omp_taskloop_tasks(long long lower, long long upper,
                                 long long stride, int is_increasing,
                                 int is_unsigned, long long grainsize,
                                 long long num_tasks, int is_strict) {
  const unsigned long long count =
      rex_count_iterations(lower, upper, stride, is_increasing, is_unsigned);
  unsigned long long tasks = 10ULL * omp_get_num_threads();
  if (grainsize > 0)
    tasks = is_strict ? (count + grainsize - 1) / grainsize : count / grainsize;
  else if (num_tasks > 0)
    tasks = num_tasks;
  if (tasks == 0)
    tasks = 1;
  return tasks < count ? tasks : count;
}

int rex_omp_taskloop_part(long long task, long long tasks,
                          long long strict_size, long long *lower,
                          long long *upper, long long stride, int is_increasing,
                          int is_unsigned) {
  const unsigned long long count =
      rex_count_iterations(*lower, *upper, stride, is_increasing, is_unsigned);
  unsigned long long size = strict_size;
  unsigned long long first = task * size;
  if (strict_size == 0) {
    /* The first tasks take the iterations that are left over. */
    const unsigned long long rest = count % tasks;
    const unsigned long long number = task;
    size = count / tasks;
    first = number * size + (number < rest ? number : rest);
    size += number < rest;
  }
  if (size > count - first)
    size = count - first;
  *lower += first * stride;
  *upper = *lower + (size - 1) * stride;
  return first + size == count;
}

/* The LLVM runtime numbers the iterations of each loop from 0. */
struct kmp_dim {
  long long lower, upper, stride;
};
void __kmpc_doacross_init(ident_t *, int, int, const struct kmp_dim *);
void __kmpc_doacross_wait(ident_t *, int, const long long *);
void __kmpc_doacross_post(ident_t *, int, const long long *);
void __kmpc_doacross_fini(ident_t *, int);

/* The cancellation barrier of LLVM's runtime reads the request after the
   barrier. A thread that is faster can cancel the region before that, and then
   the threads leave after different barriers. Here the threads count the
   barriers, and a request has the number of the next one.

   A thread can't leave the region from a function that the region calls. The
   other ones then also wait at the barriers of that function, and all threads
   leave after the first barrier that is not in such a function.

   When the runtime hands out the iterations of a loop, it counts on every
   thread to ask for some. The team therefore keeps a list of these loops. A
   thread that waits to leave takes part in those that it has missed, but does
   nothing with the iterations. If iterations of the loop wait for earlier ones,
   it says that its own are done. */
typedef struct rex_loop {
  int size;
  int is_unsigned;
  int schedule;
  int64_t lower, upper, stride, chunk;
  /* The loops of an ordered clause with a parameter, or null */
  int depth;
  struct kmp_dim *dimensions;
  struct rex_loop *next;
} rex_loop_t;

typedef struct rex_team {
  int threads;
  int request;
  /* The number of the last barrier in a function */
  int function_barrier;
  /* How many threads have come to a barrier, or left the region */
  int64_t arrivals;
  int departures;
  /* The last loop ahead of the last barrier, and those behind it */
  rex_loop_t *loops;
} rex_team_t;

typedef struct rex_region {
  /* Null if the program can't cancel anything */
  rex_team_t *team;
  rex_loop_t *last_loop;
  /* The dimensions of the loop that starts next */
  int depth;
  struct kmp_dim *dimensions;
  int barriers;
  int level;
  struct rex_region *outer;
} rex_region_t;

/* The regions around the running code that can be canceled. Only the threads
   of a region run its tasks, so the tasks need no copy of this. */
static _Thread_local rex_region_t *rex_innermost_region = NULL;

static void *rex_allocate(size_t size) {
  void *result = calloc(1, size);
  if (result == NULL) {
    fprintf(stderr, "REX OpenMP lowering: no memory for a region\n");
    ROSE_ABORT();
  }
  return result;
}

static void rex_free_loops(rex_loop_t *loop, const rex_loop_t *end) {
  while (loop != end) {
    rex_loop_t *next = loop->next;
    free(loop->dimensions);
    free(loop);
    loop = next;
  }
}

/* The first thread makes the state that the threads share. */
static rex_team_t *rex_get_team(void **state) {
  rex_team_t *team = __atomic_load_n(state, __ATOMIC_ACQUIRE);
  if (team != NULL)
    return team;
  rex_team_t *own = rex_allocate(sizeof *own);
  own->threads = omp_get_num_threads();
  own->loops = rex_allocate(sizeof *own->loops);
  void *other = NULL;
  if (__atomic_compare_exchange_n(state, &other, own, false, __ATOMIC_ACQ_REL,
                                  __ATOMIC_ACQUIRE))
    return own;
  free(own->loops);
  free(own);
  return other;
}

void rex_omp_enter_region(void **state) {
  rex_region_t *region = rex_allocate(sizeof *region);
  if (omp_get_cancellation()) {
    region->team = rex_get_team(state);
    region->last_loop = region->team->loops;
  }
  region->level = omp_get_level();
  region->outer = rex_innermost_region;
  rex_innermost_region = region;
}

void rex_omp_leave_region(void) {
  rex_region_t *region = rex_innermost_region;
  rex_team_t *team = region->team;
  rex_innermost_region = region->outer;
  free(region);
  if (team == NULL || __atomic_add_fetch(&team->departures, 1,
                                         __ATOMIC_ACQ_REL) != team->threads)
    return;
  rex_free_loops(team->loops, NULL);
  free(team);
}

static void rex_start_loop(const rex_loop_t *loop) {
  const int thread = __kmpc_global_thread_num(NULL);
  if (loop->is_unsigned)
    __kmpc_dispatch_init_8u(NULL, thread, loop->schedule, loop->lower,
                            loop->upper, loop->stride, loop->chunk);
  else if (loop->size == 8)
    __kmpc_dispatch_init_8(NULL, thread, loop->schedule, loop->lower,
                           loop->upper, loop->stride, loop->chunk);
  else
    __kmpc_dispatch_init_4(NULL, thread, loop->schedule, (int)loop->lower,
                           (int)loop->upper, (int)loop->stride,
                           (int)loop->chunk);
}

static bool rex_is_ordered(const rex_loop_t *loop) {
  const int schedule = SCHEDULE_WITHOUT_MODIFIERS(loop->schedule);
  return schedule >= kmp_sched_ordered_first &&
         schedule <= kmp_sched_ordered_last;
}

/* Says that iterations of a loop are done, for the threads that wait for them.
   The loop can stand for only the outer ones of the ordered clause. */
static void rex_post_iterations(const rex_loop_t *loop, int64_t lower,
                                int64_t upper) {
  const bool is_increasing = loop->stride > 0;
  unsigned long long inner = 1;
  for (int k = 0; k < loop->depth; k++)
    inner *= loop->dimensions[k].upper + 1;
  inner /= rex_count_iterations(loop->lower, loop->upper, loop->stride,
                                is_increasing, loop->is_unsigned);
  unsigned long long number =
      inner * (rex_count_iterations(loop->lower, lower, loop->stride,
                                    is_increasing, loop->is_unsigned) -
               1);
  const unsigned long long end =
      number + inner * rex_count_iterations(lower, upper, loop->stride,
                                            is_increasing, loop->is_unsigned);
  for (; number < end; ++number) {
    long long numbers[loop->depth];
    unsigned long long rest = number;
    for (int k = loop->depth - 1; k >= 0; k--) {
      const unsigned long long size = loop->dimensions[k].upper + 1;
      numbers[k] = rest % size;
      rest /= size;
    }
    __kmpc_doacross_post(NULL, __kmpc_global_thread_num(NULL), numbers);
  }
}

/* Takes the next iterations of a loop. */
static bool rex_take_iterations(const rex_loop_t *loop, int64_t *lower,
                                int64_t *upper) {
  const int thread = __kmpc_global_thread_num(NULL);
  int is_last = 0;
  int64_t stride;
  if (loop->is_unsigned)
    return __kmpc_dispatch_next_8u(NULL, thread, &is_last, (uint64_t *)lower,
                                   (uint64_t *)upper, &stride);
  if (loop->size == 8)
    return __kmpc_dispatch_next_8(NULL, thread, &is_last, lower, upper,
                                  &stride);
  int narrow_lower, narrow_upper, narrow_stride;
  if (!__kmpc_dispatch_next_4(NULL, thread, &is_last, &narrow_lower,
                              &narrow_upper, &narrow_stride))
    return false;
  *lower = narrow_lower;
  *upper = narrow_upper;
  return true;
}

/* Takes iterations of a loop, but does nothing with them.  The threads that
 * wait for their turn in an ordered loop need to know that they are done. */
static void rex_skip_loop(const rex_loop_t *loop) {
  const int thread = __kmpc_global_thread_num(NULL);
  const bool is_ordered = rex_is_ordered(loop);
  if (loop->dimensions != NULL)
    __kmpc_doacross_init(NULL, thread, loop->depth, loop->dimensions);
  rex_start_loop(loop);
  int64_t lower, upper;
  while (rex_take_iterations(loop, &lower, &upper)) {
    if (is_ordered)
      for (unsigned long long left = rex_count_iterations(
               lower, upper, loop->stride, loop->stride > 0, loop->is_unsigned);
           left != 0; --left) {
        if (loop->size == 8)
          __kmpc_dispatch_fini_8(NULL, thread);
        else
          __kmpc_dispatch_fini_4(NULL, thread);
      }
    if (loop->dimensions != NULL)
      rex_post_iterations(loop, lower, upper);
  }
  if (loop->dimensions != NULL)
    __kmpc_doacross_fini(NULL, thread);
}

static void rex_skip_missed_loops(rex_region_t *region) {
  rex_loop_t *loop;
  while ((loop = __atomic_load_n(&region->last_loop->next, __ATOMIC_ACQUIRE)) !=
         NULL) {
    rex_skip_loop(loop);
    region->last_loop = loop;
  }
}

static void rex_wait_in_region(rex_region_t *region, bool is_leaving) {
  rex_team_t *team = region->team;
  const int64_t all = (int64_t)(region->barriers + 1) * team->threads;
  __atomic_add_fetch(&team->arrivals, 1, __ATOMIC_ACQ_REL);
  if (is_leaving) {
    while (__atomic_load_n(&team->arrivals, __ATOMIC_ACQUIRE) < all) {
      rex_skip_missed_loops(region);
      sched_yield();
    }
    rex_skip_missed_loops(region);
  }
  const int thread = __kmpc_global_thread_num(NULL);
  __kmpc_barrier(NULL, thread);
  ++region->barriers;
  /* All threads are at the same loop now. */
  if (omp_get_thread_num() == 0) {
    rex_free_loops(team->loops, region->last_loop);
    team->loops = region->last_loop;
  }
}

/* Whether a thread canceled the region ahead of the last barrier */
static bool rex_is_region_ending(const rex_region_t *region) {
  const int request = __atomic_load_n(&region->team->request, __ATOMIC_ACQUIRE);
  return request != 0 && request <= region->barriers;
}

static int rex_leave_at_barrier(rex_region_t *region, bool is_leaving) {
  rex_wait_in_region(region, is_leaving);
  if (!rex_is_region_ending(region))
    return 0;
  while (region->barriers <=
         __atomic_load_n(&region->team->function_barrier, __ATOMIC_ACQUIRE))
    rex_wait_in_region(region, true);
  return 1;
}

int rex_omp_leave_at_barrier(void) {
  rex_region_t *region = rex_innermost_region;
  if (region->team != NULL)
    return rex_leave_at_barrier(region, false);
  __kmpc_barrier(NULL, __kmpc_global_thread_num(NULL));
  return 0;
}

int rex_omp_check_region(void) {
  rex_region_t *region = rex_innermost_region;
  return region->team != NULL &&
         __atomic_load_n(&region->team->request, __ATOMIC_ACQUIRE) != 0 &&
         rex_leave_at_barrier(region, true);
}

int rex_omp_cancel_region(void) {
  rex_region_t *region = rex_innermost_region;
  if (region->team == NULL)
    return 0;
  /* The threads that cancel the region at the same time are ahead of the same
     barrier. */
  __atomic_store_n(&region->team->request, region->barriers + 1,
                   __ATOMIC_RELEASE);
  return rex_leave_at_barrier(region, true);
}

/* The region of the running code, if it can be canceled. Another one can be
   inside of the region that rex_innermost_region describes. */
static rex_region_t *rex_get_region(void) {
  rex_region_t *region = rex_innermost_region;
  return region != NULL && region->team != NULL &&
                 region->level == omp_get_level()
             ? region
             : NULL;
}

/* Tell the threads that wait to leave that more barriers follow. */
static void rex_announce_barriers(const rex_region_t *region, int barriers) {
  __atomic_store_n(&region->team->function_barrier, region->barriers + barriers,
                   __ATOMIC_RELEASE);
}

void rex_omp_barrier(void) {
  rex_region_t *region = rex_get_region();
  if (region == NULL) {
    __kmpc_barrier(NULL, __kmpc_global_thread_num(NULL));
    return;
  }
  rex_announce_barriers(region, 1);
  rex_wait_in_region(region, false);
}

void *rex_omp_copyprivate(void *source) {
  const int thread = __kmpc_global_thread_num(NULL);
  rex_region_t *region = rex_get_region();
  if (region == NULL)
    return __kmpc_copyprivate_light(NULL, thread, source);
  rex_announce_barriers(region, 1);
  __atomic_add_fetch(&region->team->arrivals, 1, __ATOMIC_ACQ_REL);
  source = __kmpc_copyprivate_light(NULL, thread, source);
  ++region->barriers;
  return source;
}

void rex_omp_start_loop(int size, int is_unsigned, int schedule, int64_t lower,
                        int64_t upper, int64_t stride, int64_t chunk) {
  rex_loop_t description = {size,   is_unsigned, schedule, lower, upper,
                            stride, chunk,       0,        NULL,  NULL};
  rex_region_t *region = rex_get_region();
  if (region != NULL) {
    description.depth = region->depth;
    description.dimensions = region->dimensions;
    region->dimensions = NULL;
    rex_loop_t **link = &region->last_loop->next;
    rex_loop_t *loop = __atomic_load_n(link, __ATOMIC_ACQUIRE);
    if (loop == NULL) {
      rex_loop_t *own = rex_allocate(sizeof *own);
      *own = description;
      if (__atomic_compare_exchange_n(link, &loop, own, false, __ATOMIC_ACQ_REL,
                                      __ATOMIC_ACQUIRE))
        loop = own;
      else
        free(own);
    }
    if (loop->dimensions != description.dimensions)
      free(description.dimensions);
    region->last_loop = loop;
  }
  rex_start_loop(&description);
}

/* All threads look for a request between two barriers, so no thread can cancel
   the next loop before that. The runtime's function waits three times if there
   is a request, and withdraws it. */
void rex_omp_end_cancellation(int construct) {
  const int thread = __kmpc_global_thread_num(NULL);
  rex_region_t *region = rex_get_region();
  if (region != NULL)
    rex_announce_barriers(region, 2);
  if (region != NULL)
    rex_wait_in_region(region, false);
  else
    __kmpc_barrier(NULL, thread);
  if (!__kmpc_cancellationpoint(NULL, thread, construct)) {
    rex_omp_barrier();
    return;
  }
  const int barriers = 3;
  if (region != NULL) {
    rex_announce_barriers(region, barriers);
    __atomic_add_fetch(&region->team->arrivals, barriers, __ATOMIC_ACQ_REL);
  }
  (void)__kmpc_cancel_barrier(NULL, thread);
  if (region != NULL)
    region->barriers += barriers;
}

/* The LLVM runtime expects that a teams construct has created the team. The
   only team gets one part with all iterations. */
void rex_omp_distribute_init_4(ident_t *location, int thread, int schedule,
                               int *last, int *lower, int *upper, int *stride,
                               int step, int chunk) {
  if (omp_get_num_teams() > 1) {
    __kmpc_for_static_init_4(location, thread, schedule, last, lower, upper,
                             stride, step, chunk);
    return;
  }
  *last = 1;
  *stride = (unsigned)*upper - *lower + step;
}

void rex_omp_distribute_init_8(ident_t *location, int thread, int schedule,
                               int *last, int64_t *lower, int64_t *upper,
                               int64_t *stride, int64_t step, int64_t chunk) {
  if (omp_get_num_teams() > 1) {
    __kmpc_for_static_init_8(location, thread, schedule, last, lower, upper,
                             stride, step, chunk);
    return;
  }
  *last = 1;
  *stride = (uint64_t)*upper - *lower + step;
}

void rex_omp_distribute_init_8u(ident_t *location, int thread, int schedule,
                                int *last, uint64_t *lower, uint64_t *upper,
                                int64_t *stride, int64_t step, int64_t chunk) {
  if (omp_get_num_teams() > 1) {
    __kmpc_for_static_init_8u(location, thread, schedule, last, lower, upper,
                              stride, step, chunk);
    return;
  }
  *last = 1;
  *stride = *upper - *lower + step;
}

/* The bounds and the stride of a loop, and whether the bounds are unsigned */
enum { REX_LOOP_SIZE = 4 };

/* The number of iterations of a loop until a value */
static unsigned long long rex_count_until(const long long *loop,
                                          long long value) {
  return rex_count_iterations(loop[0], value, loop[2], loop[2] > 0, loop[3]);
}

static long long rex_last_iteration(const long long *loop) {
  const unsigned long long count = rex_count_until(loop, loop[1]);
  /* The runtime expects that every loop has an iteration. */
  return count != 0 ? count - 1 : 0;
}

/* Returns whether the loops have such an iteration. */
static int rex_number_iteration(int count, const long long *loops,
                                const long long *iteration,
                                long long *numbers) {
  for (int k = 0; k < count; k++) {
    const long long *loop = loops + REX_LOOP_SIZE * k;
    const unsigned long long number = rex_count_until(loop, iteration[k]) - 1;
    if (number > (unsigned long long)rex_last_iteration(loop) ||
        loop[0] + number * loop[2] != (unsigned long long)iteration[k])
      return 0;
    numbers[k] = number;
  }
  return 1;
}

void rex_omp_doacross_init(int count, const long long *loops) {
  struct kmp_dim dimensions[count];
  for (int k = 0; k < count; k++) {
    dimensions[k].lower = 0;
    dimensions[k].upper = rex_last_iteration(loops + REX_LOOP_SIZE * k);
    dimensions[k].stride = 1;
  }
  rex_region_t *region = rex_get_region();
  if (region != NULL) {
    region->depth = count;
    region->dimensions = rex_allocate(sizeof dimensions);
    memcpy(region->dimensions, dimensions, sizeof dimensions);
  }
  __kmpc_doacross_init(NULL, __kmpc_global_thread_num(NULL), count, dimensions);
}

void rex_omp_doacross_post(int count, const long long *loops,
                           const long long *iteration) {
  long long numbers[count];
  if (rex_number_iteration(count, loops, iteration, numbers))
    __kmpc_doacross_post(NULL, __kmpc_global_thread_num(NULL), numbers);
}

void rex_omp_doacross_wait(int count, const long long *loops,
                           const long long *iteration) {
  long long numbers[count];
  if (rex_number_iteration(count, loops, iteration, numbers))
    __kmpc_doacross_wait(NULL, __kmpc_global_thread_num(NULL), numbers);
}

void rex_omp_doacross_wait_previous(int count, const long long *loops,
                                    const long long *iteration) {
  long long numbers[count];
  if (!rex_number_iteration(count, loops, iteration, numbers))
    return;
  for (int k = count - 1; k >= 0; k--) {
    if (numbers[k]-- > 0) {
      __kmpc_doacross_wait(NULL, __kmpc_global_thread_num(NULL), numbers);
      return;
    }
    numbers[k] = rex_last_iteration(loops + REX_LOOP_SIZE * k);
  }
}

void rex_omp_doacross_fini(void) {
  __kmpc_doacross_fini(NULL, __kmpc_global_thread_num(NULL));
}

/* The tasks of a region inside of a canceled one belong to that region. */
static bool rex_is_region_canceled(void) {
  const rex_region_t *region = rex_get_region();
  return region != NULL &&
         __atomic_load_n(&region->team->request, __ATOMIC_ACQUIRE) != 0;
}

int rex_omp_check_task(void) {
  return rex_is_region_canceled() ||
         __kmpc_cancellationpoint(NULL, __kmpc_global_thread_num(NULL), 4);
}

static rex_task_payload_t *rex_get_payload(void *task_ptr) {
  rex_kmp_task_t *task = (rex_kmp_task_t *)task_ptr;
  if (task == NULL || task->shareds == NULL) {
    fprintf(stderr, "REX OpenMP lowering: invalid task payload\n");
    ROSE_ABORT();
  }
  return (rex_task_payload_t *)task->shareds;
}

static int rex_task_entry(int gtid, void *task_ptr) {
  (void)gtid;
  rex_task_payload_t *payload = rex_get_payload(task_ptr);
  if (!rex_is_region_canceled())
    payload->runner(payload->runner_data);
  return 0;
}

/* The runtime also calls this for tasks that it discards. */
static int rex_task_destructor(int gtid, void *task_ptr) {
  (void)gtid;
  rex_task_payload_t *payload = rex_get_payload(task_ptr);
  payload->cleanup(payload->cleanup_data);
  return 0;
}

static void rex_submit_task(void (*runner)(void *), void *runner_data,
                            void (*cleanup)(void *), void *cleanup_data,
                            bool if_clause, unsigned untied, bool final_clause,
                            rex_dependences_t *dependences) {
  if (runner == NULL || cleanup == NULL || untied > 1) {
    fprintf(stderr, "REX OpenMP lowering: invalid task submission\n");
    ROSE_ABORT();
  }

  const int gtid = __kmpc_global_thread_num(NULL);
  const int has_destructor = 8;
  const int flags = (untied ? 0 : 1) | (final_clause ? 2 : 0) | has_destructor;
  rex_kmp_task_t *task = (rex_kmp_task_t *)__kmpc_omp_task_alloc(
      NULL, gtid, flags, sizeof(rex_kmp_task_t), sizeof(rex_task_payload_t),
      (void *)rex_task_entry);
  if (task == NULL || task->shareds == NULL) {
    fprintf(stderr, "REX OpenMP lowering: __kmpc_omp_task_alloc failed\n");
    ROSE_ABORT();
  }

  rex_task_payload_t *payload = (rex_task_payload_t *)task->shareds;
  payload->runner = runner;
  payload->runner_data = runner_data;
  payload->cleanup = cleanup;
  payload->cleanup_data = cleanup_data;
  task->data1.destructors = rex_task_destructor;

  if (if_clause && dependences != NULL) {
    (void)__kmpc_omp_task_with_deps(NULL, gtid, task, dependences->count,
                                    dependences->items, 0, NULL);
  } else if (if_clause) {
    (void)__kmpc_omp_task(NULL, gtid, task);
  } else {
    if (dependences != NULL)
      __kmpc_omp_wait_deps(NULL, gtid, dependences->count, dependences->items,
                           0, NULL);
    __kmpc_omp_task_begin_if0(NULL, gtid, task);
    runner(runner_data);
    __kmpc_omp_task_complete_if0(NULL, gtid, task);
  }
  free(dependences);
}

void XOMP_task(void (*fn)(void *), void *data, void (*cpyfn)(void *, void *),
               long arg_size, long arg_align, bool if_clause, unsigned untied,
               bool final_clause, void *dependences) {
  if (fn == NULL || arg_size < 0 || arg_align < 0 || untied > 1 ||
      (arg_size > 0 && (data == NULL || arg_align == 0))) {
    fprintf(stderr, "REX OpenMP lowering: invalid task capture arguments\n");
    ROSE_ABORT();
  }

  void *capture = NULL;
  if (arg_size > 0) {
    const size_t size = (size_t)arg_size;
    const size_t alignment = (size_t)arg_align;
    if ((alignment & (alignment - 1)) != 0 ||
        size > SIZE_MAX - (alignment - 1)) {
      fprintf(stderr, "REX OpenMP lowering: invalid task capture layout\n");
      ROSE_ABORT();
    }
    capture = alignment <= _Alignof(max_align_t)
                  ? malloc(size)
                  : aligned_alloc(alignment,
                                  (size + alignment - 1) & ~(alignment - 1));
    if (capture == NULL) {
      fprintf(stderr, "REX OpenMP lowering: task capture allocation failed\n");
      ROSE_ABORT();
    }
    if (cpyfn != NULL)
      cpyfn(capture, data);
    else
      memcpy(capture, data, size);
  }
  rex_submit_task(fn, capture, free, capture, if_clause, untied, final_clause,
                  (rex_dependences_t *)dependences);
}

void rex_omp_task_owned(void (*fn)(void *), void *capture,
                        void (*destroy)(void *), bool if_clause,
                        unsigned untied, bool final_clause, void *dependences) {
  rex_submit_task(fn, capture, destroy, capture, if_clause, untied,
                  final_clause, (rex_dependences_t *)dependences);
}

void XOMP_taskwait(void) {
  (void)__kmpc_omp_taskwait(NULL, __kmpc_global_thread_num(NULL));
}

void XOMP_barrier(void) { rex_omp_barrier(); }
