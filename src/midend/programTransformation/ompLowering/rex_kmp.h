#ifndef REX_KMP_H
#define REX_KMP_H

#include <assert.h>
#include <stddef.h>

#include <stdint.h>

#ifdef __cplusplus
#include <limits>
#endif

#include "libxomp.h"

typedef struct ident {
  int reserved_1;
  int flags;
  int reserved_2;
  int reserved_3;
  char const *psource;
} ident_t;

struct __tgt_offload_entry {
  void *addr;       // Pointer to the offload entry info (function or global)
  char *name;       // Name of the function or global
  size_t size;      // Size of the entry info (0 if it is a function)
  int32_t flags;    // Flags associated with the entry, e.g. 'link'.
  int32_t reserved; // Reserved, to be used by the runtime library.
};

struct __tgt_device_image {
  void *ImageStart; // Pointer to the target code start
  void *ImageEnd;   // Pointer to the target code end
  struct __tgt_offload_entry
      *EntriesBegin; // Begin of table with all target entries
  struct __tgt_offload_entry *EntriesEnd; // End of table (non inclusive)
};

struct __tgt_bin_desc {
  int32_t NumDeviceImages; // Number of device types supported
  struct __tgt_device_image
      *DeviceImages; // Array of device images (1 per dev. type)
  struct __tgt_offload_entry
      *HostEntriesBegin; // Begin of table with all host entries
  struct __tgt_offload_entry *HostEntriesEnd; // End of table (non inclusive)
};

#if defined(__clang__) || defined(__GNUC__)
#pragma push_macro("Version")
#pragma push_macro("NumArgs")
#pragma push_macro("ArgsBase")
#pragma push_macro("Args")
#pragma push_macro("ArgSizes")
#pragma push_macro("ArgTypes")
#pragma push_macro("ArgNames")
#pragma push_macro("ArgMappers")
#pragma push_macro("Tripcount")
#pragma push_macro("Flags")
#pragma push_macro("Teams")
#pragma push_macro("Threads")
#pragma push_macro("DynCGroupMem")
#endif
#undef Version
#undef NumArgs
#undef ArgsBase
#undef Args
#undef ArgSizes
#undef ArgTypes
#undef ArgNames
#undef ArgMappers
#undef Tripcount
#undef Flags
#undef Teams
#undef Threads
#undef DynCGroupMem

struct __tgt_kernel_arguments {
  int32_t Version;
  int32_t NumArgs;
  void **ArgsBase;
  void **Args;
  int64_t *ArgSizes;
  int64_t *ArgTypes;
  void **ArgNames;
  void **ArgMappers;
  int64_t Tripcount;
  int64_t Flags;
  int32_t Teams[3];
  int32_t Threads[3];
  int32_t DynCGroupMem;
};

#if defined(__clang__) || defined(__GNUC__)
#pragma pop_macro("DynCGroupMem")
#pragma pop_macro("Threads")
#pragma pop_macro("Teams")
#pragma pop_macro("Flags")
#pragma pop_macro("Tripcount")
#pragma pop_macro("ArgMappers")
#pragma pop_macro("ArgNames")
#pragma pop_macro("ArgTypes")
#pragma pop_macro("ArgSizes")
#pragma pop_macro("Args")
#pragma pop_macro("ArgsBase")
#pragma pop_macro("NumArgs")
#pragma pop_macro("Version")
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*kmpc_micro_t)(int *, int *, ...);
/* Transfer capture ownership; destroy runs once after the task body. */
void rex_omp_task_owned(void (*fn)(void *), void *capture,
                        void (*destroy)(void *), bool if_clause,
                        unsigned untied, bool final_clause, void *dependences);
/* Show the message of an error directive at the position source. */
void rex_omp_error(const char *source, int is_fatal, const char *message);
/* Add a dependence on the storage at address to a list that starts as a null
   pointer. The task that gets the list releases it, or the function that waits
   for the tasks that the list depends on. */
void rex_omp_add_dependence(void **dependences, const void *address, int kind);
void rex_omp_wait_for_dependences(void *dependences);
/* The number of tasks for a taskloop construct whose index goes from lower to
   upper. The bounds and the stride of an unsigned index have the same bits as
   its values, so the sign of the stride does not tell the direction. The sizes
   of the clauses are 0 if there is no such clause. */
long long rex_omp_taskloop_tasks(long long lower, long long upper,
                                 long long stride, int is_increasing,
                                 int is_unsigned, long long grainsize,
                                 long long num_tasks, int is_strict);
/* Changes the bounds to those of one of the tasks, and returns whether it has
   the last iteration. All tasks but the last have strict_size iterations if
   that is not 0. */
int rex_omp_taskloop_part(long long task, long long tasks,
                          long long strict_size, long long *lower,
                          long long *upper, long long stride, int is_increasing,
                          int is_unsigned);
/* Each thread calls these at the start and the end of a parallel region that
   can be canceled. The threads share the state, which is null at first.
   Explicit tasks that have not started when the region is canceled don't run.
 */
void rex_omp_enter_region(void **state);
void rex_omp_leave_region(void);
/* Cancel such a region, look for a request, or wait at a barrier of the region.
   These return whether the thread has to leave the region, which all threads do
   after the same barrier. */
int rex_omp_cancel_region(void);
int rex_omp_check_region(void);
int rex_omp_leave_at_barrier(void);
/* Whether the taskgroup or the region of a task has been canceled */
int rex_omp_check_task(void);
/* Such a region uses these where its threads can't leave: inside of constructs
   and in functions that it calls. A function outside of a parallel region
   always uses them, since every region can call it. */
void rex_omp_barrier(void);
void *rex_omp_copyprivate(void *source);
/* Start a loop whose iterations the runtime hands out. The size is that of the
   loop's variable. */
void rex_omp_start_loop(int size, int is_unsigned, int schedule, int64_t lower,
                        int64_t upper, int64_t stride, int64_t chunk);
/* The barrier after a loop or sections that can be canceled. The next ones
   start without a cancellation. */
void rex_omp_end_cancellation(int construct);
/* Loops whose iterations wait for earlier ones. There are the bounds and the
   stride of each loop and whether the bounds are unsigned, and the values of
   the indices in an iteration. */
void rex_omp_doacross_init(int count, const long long *loops);
void rex_omp_doacross_post(int count, const long long *loops,
                           const long long *iteration);
void rex_omp_doacross_wait(int count, const long long *loops,
                           const long long *iteration);
/* Wait for the iteration before this one. */
void rex_omp_doacross_wait_previous(int count, const long long *loops,
                                    const long long *iteration);
void rex_omp_doacross_fini(void);
void __kmpc_fork_call(ident_t *, int, kmpc_micro_t, ...);
void __kmpc_atomic_start(void);
void __kmpc_atomic_end(void);
void __kmpc_push_num_threads(ident_t *, int, int);
void __kmpc_fork_teams(ident_t *, int, kmpc_micro_t, ...);
void __kmpc_push_num_teams(ident_t *, int, int, int);
int __kmpc_global_thread_num(ident_t *);
int __kmpc_single(ident_t *, int);
void __kmpc_end_single(ident_t *, int);
void *__kmpc_copyprivate_light(ident_t *, int, void *);
int __kmpc_master(ident_t *, int);
void __kmpc_end_master(ident_t *, int);
int __kmpc_masked(ident_t *, int, int);
void __kmpc_end_masked(ident_t *, int);
void __kmpc_barrier(ident_t *, int);
int __kmpc_cancel(ident_t *, int, int);
int __kmpc_cancellationpoint(ident_t *, int, int);
int __kmpc_cancel_barrier(ident_t *, int);
void __kmpc_ordered(ident_t *, int);
void __kmpc_end_ordered(ident_t *, int);
void __kmpc_critical(ident_t *, int, void *);
void __kmpc_end_critical(ident_t *, int, void *);
void __kmpc_flush(ident_t *);
int __kmpc_in_parallel(ident_t *);
int __kmpc_serialized_parallel(ident_t *, int);
void __kmpc_end_serialized_parallel(ident_t *, int);
void *__kmpc_omp_task_alloc(ident_t *, int, int, size_t, size_t, void *);
int __kmpc_omp_task(ident_t *, int, void *);
int __kmpc_omp_task_with_deps(ident_t *, int, void *, int, void *, int, void *);
void __kmpc_omp_wait_deps(ident_t *, int, int, void *, int, void *);
void __kmpc_omp_task_begin_if0(ident_t *, int, void *);
void __kmpc_omp_task_complete_if0(ident_t *, int, void *);
int __kmpc_omp_taskwait(ident_t *, int);
int __kmpc_omp_taskyield(ident_t *, int, int);
void __kmpc_error(ident_t *, int, const char *);
void __kmpc_taskgroup(ident_t *, int);
void __kmpc_end_taskgroup(ident_t *, int);
void *__kmpc_threadprivate_cached(ident_t *, int, void *, size_t, void ***);
void __kmpc_for_static_init_4(ident_t *, int, int, int *, int *, int *, int *,
                              int, int);
void __kmpc_for_static_init_8(ident_t *, int, int, int *, int64_t *, int64_t *,
                              int64_t *, int64_t, int64_t);
void __kmpc_for_static_init_8u(ident_t *, int, int, int *, uint64_t *,
                               uint64_t *, int64_t *, int64_t, int64_t);
void __kmpc_for_static_fini(ident_t *, int);
/* Give a team its part of a loop. There can also be only one team. */
void rex_omp_distribute_init_4(ident_t *, int, int, int *last, int *lower,
                               int *upper, int *stride, int step, int chunk);
void rex_omp_distribute_init_8(ident_t *, int, int, int *last, int64_t *lower,
                               int64_t *upper, int64_t *stride, int64_t step,
                               int64_t chunk);
void rex_omp_distribute_init_8u(ident_t *, int, int, int *last, uint64_t *lower,
                                uint64_t *upper, int64_t *stride, int64_t step,
                                int64_t chunk);
void __kmpc_dispatch_fini_4(ident_t *, int);
void __kmpc_dispatch_fini_8(ident_t *, int);
void __kmpc_dispatch_fini_8u(ident_t *, int);
void __kmpc_dispatch_init_4(ident_t *, int, int, int, int, int, int);
void __kmpc_dispatch_init_8(ident_t *, int, int, int64_t, int64_t, int64_t,
                            int64_t);
void __kmpc_dispatch_init_8u(ident_t *, int, int, uint64_t, uint64_t, int64_t,
                             int64_t);
int __kmpc_dispatch_next_4(ident_t *, int, int *, int *, int *, int *);
int __kmpc_dispatch_next_8(ident_t *, int, int *, int64_t *, int64_t *,
                           int64_t *);
int __kmpc_dispatch_next_8u(ident_t *, int, int *, uint64_t *, uint64_t *,
                            int64_t *);

int __tgt_target_teams(int64_t device_id, void *host_ptr, int32_t arg_num,
                       void **args_base, void **args, int64_t *arg_sizes,
                       int64_t *arg_types, int32_t num_teams,
                       int32_t thread_limit);
int __tgt_target_kernel(ident_t *loc, int64_t device_id, int32_t num_teams,
                        int32_t thread_limit, void *host_ptr,
                        struct __tgt_kernel_arguments *kernel_args);

int __rex_real___tgt_target(int64_t device_id, void *host_ptr, int32_t arg_num,
                            void **args_base, void **args, int64_t *arg_sizes,
                            int64_t *arg_types) __asm__("__tgt_target");
int __rex_real___tgt_target_teams(
    int64_t device_id, void *host_ptr, int32_t arg_num, void **args_base,
    void **args, int64_t *arg_sizes, int64_t *arg_types, int32_t num_teams,
    int32_t thread_limit) __asm__("__tgt_target_teams");
int __rex_real___tgt_target_kernel(
    ident_t *loc, int64_t device_id, int32_t num_teams, int32_t thread_limit,
    void *host_ptr,
    struct __tgt_kernel_arguments *kernel_args) __asm__("__tgt_target_kernel");

// creates the host to target data mapping, stores it in the
// libomptarget.so internal structure (an entry in a stack of data maps) and
// passes the data to the device;
void __tgt_target_data_begin(int64_t DeviceId, int32_t ArgNum, void **ArgsBase,
                             void **Args, int64_t *ArgSizes, int64_t *ArgTypes);
void __rex_real___tgt_target_data_begin(
    int64_t DeviceId, int32_t ArgNum, void **ArgsBase, void **Args,
    int64_t *ArgSizes, int64_t *ArgTypes) __asm__("__tgt_target_data_begin");

// passes data from the target, release target memory and destroys the
// host-target mapping (top entry from the stack of data maps) created by
// the last __tgt_target_data_begin
void __tgt_target_data_end(int64_t DeviceId, int32_t ArgNum, void **ArgsBase,
                           void **Args, int64_t *ArgSizes, int64_t *ArgTypes);
void __rex_real___tgt_target_data_end(
    int64_t DeviceId, int32_t ArgNum, void **ArgsBase, void **Args,
    int64_t *ArgSizes, int64_t *ArgTypes) __asm__("__tgt_target_data_end");

void __tgt_target_data_update(int64_t DeviceId, int32_t ArgNum, void **ArgsBase,
                              void **Args, int64_t *ArgSizes,
                              int64_t *ArgTypes);
void __rex_real___tgt_target_data_update(
    int64_t DeviceId, int32_t ArgNum, void **ArgsBase, void **Args,
    int64_t *ArgSizes, int64_t *ArgTypes) __asm__("__tgt_target_data_update");

/// adds a target shared library to the target execution image
void __tgt_register_lib(struct __tgt_bin_desc *Desc);
void __rex_real___tgt_register_lib(struct __tgt_bin_desc *Desc) __asm__(
    "__tgt_register_lib");

/// removes a target shared library from the target execution image
void __tgt_unregister_lib(struct __tgt_bin_desc *Desc);
void __rex_real___tgt_unregister_lib(struct __tgt_bin_desc *Desc) __asm__(
    "__tgt_unregister_lib");

int rex___tgt_target(int64_t device_id, void *host_ptr, int32_t arg_num,
                     void **args_base, void **args, int64_t *arg_sizes,
                     int64_t *arg_types);
int rex___tgt_target_teams(int64_t device_id, void *host_ptr, int32_t arg_num,
                           void **args_base, void **args, int64_t *arg_sizes,
                           int64_t *arg_types, int32_t num_teams,
                           int32_t thread_limit);
int rex___tgt_target_kernel(int64_t device_id, int32_t num_teams,
                            int32_t thread_limit, void *host_ptr,
                            struct __tgt_kernel_arguments *kernel_args);
void rex___tgt_target_data_begin(int64_t DeviceId, int32_t ArgNum,
                                 void **ArgsBase, void **Args,
                                 int64_t *ArgSizes, int64_t *ArgTypes);
void rex___tgt_target_data_end(int64_t DeviceId, int32_t ArgNum,
                               void **ArgsBase, void **Args, int64_t *ArgSizes,
                               int64_t *ArgTypes);
void rex___tgt_target_data_update(int64_t DeviceId, int32_t ArgNum,
                                  void **ArgsBase, void **Args,
                                  int64_t *ArgSizes, int64_t *ArgTypes);
void rex_offload_init(void);
void rex_offload_fini(void);
extern ident_t rex_target_kernel_ident;

struct __tgt_bin_desc *register_cubin(const char *);

/* The number of iterations of a loop that takes steps through elements */
static inline long long rex_omp_steps(long long elements, long long step) {
  return elements > 0 ? (elements - 1) / step + 1 : 0;
}

#ifdef __cplusplus
}

template <typename Capture> void rex_omp_delete_capture(void *capture) {
  delete static_cast<Capture *>(capture);
}

/* Initializes a structure that contains only a copy of a variable.  If the
   variable is an array, only such a structure has a copy constructor. */
template <typename Value> struct rex_omp_variable {
  Value &value;
  template <typename Structure> operator Structure &() const {
    return (Structure &)value;
  }
};
template <typename Value> rex_omp_variable<Value> rex_omp_copy(Value &value) {
  rex_omp_variable<Value> result = {value};
  return result;
}

/* Loops over iterators, and loops whose index has a type that depends on a
   template parameter, count their iterations. */
template <bool IsInteger> struct rex_omp_elements {
  template <typename Low, typename High>
  static long long count(const Low &low, const High &high,
                         unsigned long long step, bool is_inclusive) {
    return rex_omp_steps(high - low + (is_inclusive ? 1 : 0), step);
  }
  template <typename Index>
  static Index find(const Index &first, unsigned long long distance) {
    Index element = first;
    element += static_cast<long long>(distance);
    return element;
  }
};
/* The type of the numbers can be too small for their difference, and the
   difference of 64-bit numbers for a signed type. */
template <> struct rex_omp_elements<true> {
  template <typename Low, typename High>
  static long long count(const Low &low, const High &high,
                         unsigned long long step, bool is_inclusive) {
    /* The loop compares both in their common type. */
    return divide(true ? low : high, true ? high : low, step, is_inclusive);
  }
  template <typename Index>
  static Index find(const Index &first, unsigned long long distance) {
    return static_cast<Index>(static_cast<unsigned long long>(first) +
                              distance);
  }

private:
  template <typename Number>
  static long long divide(Number low, Number high, unsigned long long step,
                          bool is_inclusive) {
    if (is_inclusive ? high < low : !(low < high))
      return 0;
    unsigned long long distance = static_cast<unsigned long long>(high) -
                                  static_cast<unsigned long long>(low);
    return static_cast<long long>((distance - (is_inclusive ? 0 : 1)) / step +
                                  1);
  }
};
template <typename Type> struct rex_omp_is_integer {
  static const bool value = std::numeric_limits<Type>::is_integer &&
                            sizeof(Type) <= sizeof(long long);
};
template <typename Low, typename High>
long long rex_omp_count(const Low &low, const High &high,
                        unsigned long long step, bool is_inclusive) {
  return rex_omp_elements<rex_omp_is_integer<Low>::value>::count(
      low, high, step, is_inclusive);
}
template <typename Index>
Index rex_omp_element(const Index &first, unsigned long long number,
                      unsigned long long step) {
  return rex_omp_elements<rex_omp_is_integer<Index>::value>::find(
      first, number * step);
}

#if __cplusplus >= 201103L
/* The iterators of a range-based loop in a template: its members if it has
   both, else the functions of its namespace */
template <typename Range>
auto rex_omp_find_begin(Range &range, int)
    -> decltype((void)range.end(), range.begin()) {
  return range.begin();
}
template <typename Range>
auto rex_omp_find_begin(Range &range, long) -> decltype(begin(range)) {
  return begin(range);
}
template <typename Range>
auto rex_omp_find_end(Range &range, int)
    -> decltype((void)range.begin(), range.end()) {
  return range.end();
}
template <typename Range>
auto rex_omp_find_end(Range &range, long) -> decltype(end(range)) {
  return end(range);
}
template <typename Range>
auto rex_omp_begin(Range &range) -> decltype(rex_omp_find_begin(range, 0)) {
  return rex_omp_find_begin(range, 0);
}
template <typename Range>
auto rex_omp_end(Range &range) -> decltype(rex_omp_find_end(range, 0)) {
  return rex_omp_find_end(range, 0);
}
template <typename Element, decltype(sizeof(0)) Size>
Element *rex_omp_begin(Element (&range)[Size]) {
  return range;
}
template <typename Element, decltype(sizeof(0)) Size>
Element *rex_omp_end(Element (&range)[Size]) {
  return range + Size;
}
#endif

/* Submit a task whose capture was allocated with new. */
template <typename Capture>
void rex_omp_task_owned(void (*fn)(void *), Capture *capture, bool if_clause,
                        unsigned untied, bool final_clause, void *dependences) {
  rex_omp_task_owned(fn, capture, rex_omp_delete_capture<Capture>, if_clause,
                     untied, final_clause, dependences);
}

/* The values that max and min reductions start from. Only the instances of a
   template know the type. It is an error if its limits are not known. */
template <typename Value> void rex_omp_set_largest(Value &variable) {
  typedef std::numeric_limits<Value> limits;
  (void)sizeof(char[limits::is_specialized ? 1 : -1]);
  variable = limits::max();
}

template <typename Value> void rex_omp_set_lowest(Value &variable) {
  typedef std::numeric_limits<Value> limits;
  (void)sizeof(char[limits::is_specialized ? 1 : -1]);
  variable = limits::is_integer ? limits::min() : -limits::max();
}
#endif

/* The comparisons of atomic compare constructs */
#ifdef __CUDACC__
#define REX_HOST_AND_DEVICE __host__ __device__
#else
#define REX_HOST_AND_DEVICE
#endif
static inline REX_HOST_AND_DEVICE int rex_same_float(float left, float right) {
  union {
    float value;
    uint32_t bits;
  } first, second;
  first.value = left;
  second.value = right;
  return first.bits == second.bits;
}
static inline REX_HOST_AND_DEVICE int rex_same_double(double left,
                                                      double right) {
  union {
    double value;
    uint64_t bits;
  } first, second;
  first.value = left;
  second.value = right;
  return first.bits == second.bits;
}
static inline int rex_same_long_double(long double left, long double right) {
  /* The format of x87 has 80 bits and padding. */
  return __builtin_memcmp(&left, &right,
                          __LDBL_MANT_DIG__ == 64 ? 10 : sizeof(left)) == 0;
}

static inline void *rex_pack_literal_arg_bytes(const void *src, size_t size) {
  assert(size <= sizeof(uintptr_t));
  if (size > sizeof(uintptr_t)) {
    return NULL;
  }
  uintptr_t bits = 0;
  __builtin_memcpy(&bits, src, size);
  return (void *)bits;
}

static inline int rex_direct___tgt_target(int64_t device_id, void *host_ptr,
                                          int32_t arg_num, void **args_base,
                                          void **args, int64_t *arg_sizes,
                                          int64_t *arg_types) {
  return __rex_real___tgt_target(device_id, host_ptr, arg_num, args_base, args,
                                 arg_sizes, arg_types);
}

static inline int
rex_direct___tgt_target_teams(int64_t device_id, void *host_ptr,
                              int32_t arg_num, void **args_base, void **args,
                              int64_t *arg_sizes, int64_t *arg_types,
                              int32_t num_teams, int32_t thread_limit) {
  return __rex_real___tgt_target_teams(device_id, host_ptr, arg_num, args_base,
                                       args, arg_sizes, arg_types, num_teams,
                                       thread_limit);
}

static inline int
rex_direct___tgt_target_kernel(int64_t device_id, int32_t num_teams,
                               int32_t thread_limit, void *host_ptr,
                               struct __tgt_kernel_arguments *kernel_args) {
  return __rex_real___tgt_target_kernel(&rex_target_kernel_ident, device_id,
                                        num_teams, thread_limit, host_ptr,
                                        kernel_args);
}

static inline void
rex_direct___tgt_target_data_begin(int64_t DeviceId, int32_t ArgNum,
                                   void **ArgsBase, void **Args,
                                   int64_t *ArgSizes, int64_t *ArgTypes) {
  __rex_real___tgt_target_data_begin(DeviceId, ArgNum, ArgsBase, Args, ArgSizes,
                                     ArgTypes);
}

static inline void
rex_direct___tgt_target_data_end(int64_t DeviceId, int32_t ArgNum,
                                 void **ArgsBase, void **Args,
                                 int64_t *ArgSizes, int64_t *ArgTypes) {
  __rex_real___tgt_target_data_end(DeviceId, ArgNum, ArgsBase, Args, ArgSizes,
                                   ArgTypes);
}

static inline void
rex_direct___tgt_target_data_update(int64_t DeviceId, int32_t ArgNum,
                                    void **ArgsBase, void **Args,
                                    int64_t *ArgSizes, int64_t *ArgTypes) {
  __rex_real___tgt_target_data_update(DeviceId, ArgNum, ArgsBase, Args,
                                      ArgSizes, ArgTypes);
}

int __rex_real_omp_get_default_device(void) __asm__("omp_get_default_device");
int __rex_real_omp_get_initial_device(void) __asm__("omp_get_initial_device");
void *
__rex_real_omp_get_mapped_ptr(const void *ptr,
                              int device_num) __asm__("omp_get_mapped_ptr");
int __rex_real_omp_target_memcpy(
    void *dst, const void *src, size_t length, size_t dst_offset,
    size_t src_offset, int dst_device_num,
    int src_device_num) __asm__("omp_target_memcpy");

// Whether a device number stands for the host and the host matches, or for
// another device and these do. No device has the number omp_invalid_device.
static inline int rex_omp_matches_device(int device, int host, int others) {
  if (device == -1 || device == __rex_real_omp_get_initial_device())
    return host;
  return device >= 0 && others;
}

// The host adds the results of the blocks of a kernel to a reduction variable.
// If the variable is on the device, the host has the value from there while it
// does so, and its own value again afterwards.
static inline void rex_omp_begin_reduction(int64_t device_id, void *variable,
                                           size_t size) {
  int device =
      device_id < 0 ? __rex_real_omp_get_default_device() : (int)device_id;
  void *mapped = __rex_real_omp_get_mapped_ptr(variable, device);
  if (mapped != NULL)
    __rex_real_omp_target_memcpy(variable, mapped, size, 0, 0,
                                 __rex_real_omp_get_initial_device(), device);
}

static inline void rex_omp_end_reduction(int64_t device_id, void *variable,
                                         const void *host_value, size_t size) {
  int device =
      device_id < 0 ? __rex_real_omp_get_default_device() : (int)device_id;
  int host = __rex_real_omp_get_initial_device();
  void *mapped = __rex_real_omp_get_mapped_ptr(variable, device);
  if (mapped == NULL)
    return;
  __rex_real_omp_target_memcpy(mapped, variable, size, 0, 0, device, host);
  __rex_real_omp_target_memcpy(variable, host_value, size, 0, 0, host, host);
}

#ifndef REX_KMP_INTERNAL
#define __tgt_target rex_direct___tgt_target
#define __tgt_target_teams rex_direct___tgt_target_teams
#define __tgt_target_kernel rex_direct___tgt_target_kernel
#define __tgt_target_data_begin rex_direct___tgt_target_data_begin
#define __tgt_target_data_end rex_direct___tgt_target_data_end
#define __tgt_target_data_update rex_direct___tgt_target_data_update
#endif

#endif /* REX_KMP_H */
