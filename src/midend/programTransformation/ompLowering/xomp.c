#include "rex_kmp.h"

#include "libxomp.h"

#include "ROSE_ABORT.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
                            bool if_clause, unsigned untied) {
  if (runner == NULL || cleanup == NULL || untied > 1) {
    fprintf(stderr, "REX OpenMP lowering: invalid task submission\n");
    ROSE_ABORT();
  }

  const int gtid = __kmpc_global_thread_num(NULL);
  const int flags = untied ? 0 : 1;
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

  if (if_clause) {
    (void)__kmpc_omp_task(NULL, gtid, task);
  } else {
    __kmpc_omp_task_begin_if0(NULL, gtid, task);
    rex_task_entry(gtid, task);
    __kmpc_omp_task_complete_if0(NULL, gtid, task);
  }
}

void XOMP_task(void (*fn)(void *), void *data, void (*cpyfn)(void *, void *),
               long arg_size, long arg_align, bool if_clause, unsigned untied) {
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
  rex_submit_task(fn, capture, free, capture, if_clause, untied);
}

void rex_omp_task_owned(void (*fn)(void *), void *capture,
                        void (*destroy)(void *), bool if_clause,
                        unsigned untied) {
  rex_submit_task(fn, capture, destroy, capture, if_clause, untied);
}

void XOMP_taskwait(void) {
  (void)__kmpc_omp_taskwait(NULL, __kmpc_global_thread_num(NULL));
}

void XOMP_barrier(void) {
  __kmpc_barrier(NULL, __kmpc_global_thread_num(NULL));
}
