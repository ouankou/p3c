#include "rex_kmp.h"

#include "libxomp.h"

#include "ROSE_ABORT.h"

#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int omp_get_num_threads(void);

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
  intptr_t value;
  void *ptr;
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

static int rex_task_entry(int gtid, void *task_ptr) {
  (void)gtid;
  rex_kmp_task_t *task = (rex_kmp_task_t *)task_ptr;
  if (task == NULL || task->shareds == NULL) {
    fprintf(stderr, "REX OpenMP lowering: invalid task payload\n");
    ROSE_ABORT();
  }

  rex_task_payload_t *payload = (rex_task_payload_t *)task->shareds;
  if (payload->runner == NULL || payload->cleanup == NULL) {
    fprintf(stderr, "REX OpenMP lowering: missing task runner or cleanup\n");
    ROSE_ABORT();
  }

  payload->runner(payload->runner_data);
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
  const int flags = (untied ? 0 : 1) | (final_clause ? 2 : 0);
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
    rex_task_entry(gtid, task);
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

void XOMP_barrier(void) {
  __kmpc_barrier(NULL, __kmpc_global_thread_num(NULL));
}
