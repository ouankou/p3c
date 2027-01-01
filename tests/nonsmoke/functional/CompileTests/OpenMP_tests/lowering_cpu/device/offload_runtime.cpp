// An offloading runtime that runs kernels on the host. It behaves like
// libomptarget with one device:
//
// - The device has its own memory, so data that a program does not map or does
//   not copy back is missing. Pages without access around each piece of memory
//   catch accesses outside of it.
// - The threads of a block are coroutines that run in a random order.
// - Misuse of the interface stops the program.
#include "cuda_host.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <map>
#include <numeric>
#include <random>
#include <string>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>
#include <utility>
#include <vector>

#if __has_include(<valgrind/valgrind.h>)
#include <valgrind/valgrind.h>
#endif

cuda_dimensions gridDim, blockDim, blockIdx, threadIdx;

[[noreturn]] static void fail(const std::string &message) {
  fflush(stdout);
  fprintf(stderr, "offload runtime: %s\n", message.c_str());
  _exit(70);
}

// The library for kernels, with memory for its shared arrays
#include "libxomp.h"
#define SHARED_ARRAY(name, type) type sdata_##name[1024];
SHARED_ARRAY(bool, bool)
SHARED_ARRAY(char, char)
SHARED_ARRAY(schar, signed char)
SHARED_ARRAY(uchar, unsigned char)
SHARED_ARRAY(short, short)
SHARED_ARRAY(ushort, unsigned short)
SHARED_ARRAY(int, int)
SHARED_ARRAY(uint, unsigned)
SHARED_ARRAY(long, long)
SHARED_ARRAY(ulong, unsigned long)
SHARED_ARRAY(longlong, long long)
SHARED_ARRAY(ulonglong, unsigned long long)
SHARED_ARRAY(float, float)
SHARED_ARRAY(double, double)
#undef SHARED_ARRAY
#include "xomp_cuda_lib_inlined.cu"

// ---------------------------------------------------------------------------
// Data mapping

enum : int64_t {
  TO = 0x1,
  FROM = 0x2,
  ALWAYS = 0x4,
  DELETE = 0x8,
  TARGET_PARAM = 0x20,
  LITERAL = 0x100,
  IMPLICIT = 0x200,
  CLOSE = 0x400,
  PRESENT = 0x1000,
  ATTACH = 0x4000,
  MEMBER_OF = -(int64_t(1) << 48)
};

// The number of the argument for the object that a member belongs to, or -1
static int objectOf(int64_t type) {
  return static_cast<int>(static_cast<uint64_t>(type) >> 48) - 1;
}

struct Mapping {
  char *host;
  int64_t size;
  char *device;
  int references;
  bool is_new;

  char *deviceAddress(const char *address) const {
    return device + (address - host);
  }
};

static std::map<char *, Mapping> mappings;

// The pointers of the host whose copies point to device memory. Copies back to
// the host leave them alone.
static std::map<char *, char *> attached_pointers;

static size_t pageSize() {
  static const size_t size = sysconf(_SC_PAGESIZE);
  return size;
}

static size_t usablePages(size_t size) {
  return (size + pageSize() - 1) / pageSize() * pageSize();
}

static char *allocateDeviceMemory(size_t size) {
  const size_t usable = usablePages(size);
  void *pages = mmap(nullptr, usable + 2 * pageSize(), PROT_NONE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  char *first = static_cast<char *>(pages) + pageSize();
  if (pages == MAP_FAILED ||
      mprotect(first, usable, PROT_READ | PROT_WRITE) != 0)
    fail("no device memory");
  memset(first, 0xa5, usable);
  // Put the end of the data next to the page without access.
  return first + (usable - size) / 16 * 16;
}

static void freeDeviceMemory(char *memory, size_t size) {
  const uintptr_t first =
      reinterpret_cast<uintptr_t>(memory) / pageSize() * pageSize();
  munmap(reinterpret_cast<char *>(first) - pageSize(),
         usablePages(size) + 2 * pageSize());
}

// The mapping that has a piece of host memory. Implicit list items can be
// larger than what is mapped.
static Mapping *findMapping(void *address, int64_t size, bool is_implicit) {
  char *start = static_cast<char *>(address);
  const auto next = mappings.upper_bound(start);
  if (next != mappings.begin()) {
    Mapping &mapping = std::prev(next)->second;
    if (start < mapping.host + mapping.size) {
      if (start + size > mapping.host + mapping.size && !is_implicit)
        fail("a list item extends mapped memory");
      return &mapping;
    }
  }
  if (next != mappings.end() && next->first < start + size) {
    if (!is_implicit)
      fail("a list item extends mapped memory");
    return &next->second;
  }
  return nullptr;
}

static char *findDeviceAddress(const void *address, int64_t size = 0,
                               bool is_implicit = false) {
  char *host = static_cast<char *>(const_cast<void *>(address));
  const Mapping *mapping = findMapping(host, size, is_implicit);
  return mapping != nullptr ? mapping->deviceAddress(host) : nullptr;
}

static void copyToHost(char *host, const char *device, int64_t size) {
  std::vector<std::pair<char *, char *>> pointers;
  for (auto it = attached_pointers.lower_bound(host);
       it != attached_pointers.end() && it->first < host + size; ++it)
    pointers.emplace_back(it->first, *reinterpret_cast<char **>(it->first));
  memcpy(host, device, size);
  for (const auto &[address, value] : pointers)
    memcpy(address, &value, sizeof(value));
}

static void beginMapping(void *address, int64_t size, int64_t type) {
  Mapping *mapping = findMapping(address, size, type & IMPLICIT);
  bool copies = type & ALWAYS;
  if (mapping == nullptr) {
    if (type & PRESENT)
      fail("a list item with the modifier present is missing");
    if (size == 0)
      return;
    char *host = static_cast<char *>(address);
    mapping =
        &(mappings[host] = {host, size, allocateDeviceMemory(size), 0, true});
    copies = true;
  }
  if (objectOf(type) < 0)
    ++mapping->references;
  else
    copies |= mapping->references == 1;
  if ((type & TO) && copies)
    memcpy(mapping->deviceAddress(static_cast<char *>(address)), address, size);
}

static void endMapping(void *address, int64_t size, int64_t type) {
  Mapping *mapping = findMapping(address, size, type & IMPLICIT);
  if (mapping == nullptr)
    return;
  char *host = std::max(static_cast<char *>(address), mapping->host);
  size = std::min(static_cast<char *>(address) + size,
                  mapping->host + mapping->size) -
         host;
  const bool is_member = objectOf(type) >= 0;
  if (!is_member)
    mapping->references = (type & DELETE) ? 0 : mapping->references - 1;
  const bool is_last = mapping->references <= (is_member ? 1 : 0);
  if ((type & FROM) && size > 0 && (is_last || (type & ALWAYS)))
    copyToHost(host, mapping->deviceAddress(host), size);
  if (!is_last || is_member)
    return;
  attached_pointers.erase(
      attached_pointers.lower_bound(mapping->host),
      attached_pointers.lower_bound(mapping->host + mapping->size));
  freeDeviceMemory(mapping->device, mapping->size);
  mappings.erase(mapping->host);
}

// The arguments of a runtime call
struct Arguments {
  int count;
  void **bases;
  void **addresses;
  int64_t *sizes;
  int64_t *types;
};

static void beginData(const Arguments &arguments) {
  for (auto &[host, mapping] : mappings)
    mapping.is_new = false;
  for (int i = 0; i < arguments.count; ++i) {
    const int64_t type = arguments.types[i];
    if (type & ~(TO | FROM | ALWAYS | DELETE | TARGET_PARAM | LITERAL |
                 IMPLICIT | CLOSE | PRESENT | ATTACH | MEMBER_OF))
      fail("unknown map type");
    if (objectOf(type) >= i)
      fail("the argument for a member is ahead of the one for its object");
    if (!(type & (LITERAL | ATTACH)))
      beginMapping(arguments.addresses[i], arguments.sizes[i], type);
  }
  for (int i = 0; i < arguments.count; ++i) {
    if (!(arguments.types[i] & ATTACH))
      continue;
    if (arguments.sizes[i] != sizeof(void *))
      fail("wrong size of an attached pointer");
    char *pointer = static_cast<char *>(arguments.bases[i]);
    char *target = static_cast<char *>(arguments.addresses[i]);
    const Mapping *pointer_mapping =
        findMapping(pointer, sizeof(void *), false);
    const Mapping *target_mapping = findMapping(target, 0, false);
    if (pointer_mapping == nullptr || target_mapping == nullptr ||
        !(pointer_mapping->is_new || target_mapping->is_new ||
          (arguments.types[i] & ALWAYS)))
      continue;
    char *value = target_mapping->deviceAddress(target) -
                  (target - *reinterpret_cast<char **>(pointer));
    memcpy(pointer_mapping->deviceAddress(pointer), &value, sizeof(value));
    attached_pointers[pointer] = value;
  }
}

static void endData(const Arguments &arguments) {
  for (int i = arguments.count - 1; i >= 0; --i)
    if (!(arguments.types[i] & (LITERAL | ATTACH)))
      endMapping(arguments.addresses[i], arguments.sizes[i],
                 arguments.types[i]);
}

// ---------------------------------------------------------------------------
// Kernels

enum { kMaxParameters = 40 };
using Kernel = void (*)(void *, void *, void *, void *, void *, void *, void *,
                        void *, void *, void *, void *, void *, void *, void *,
                        void *, void *, void *, void *, void *, void *, void *,
                        void *, void *, void *, void *, void *, void *, void *,
                        void *, void *, void *, void *, void *, void *, void *,
                        void *, void *, void *, void *, void *, void *);

static Kernel current_kernel;
static void *parameters[1 + kMaxParameters];

enum class ThreadState { ready, waiting, finished };

struct Thread {
  ucontext_t context;
  std::vector<char> stack;
  ThreadState state;
};

static std::vector<Thread> threads;
static ucontext_t scheduler;
static size_t current_thread;

// Only the device file knows the type of a kernel.
__attribute__((no_sanitize("function"))) static void runThread() {
  void **p = parameters;
  current_kernel(p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9],
                 p[10], p[11], p[12], p[13], p[14], p[15], p[16], p[17], p[18],
                 p[19], p[20], p[21], p[22], p[23], p[24], p[25], p[26], p[27],
                 p[28], p[29], p[30], p[31], p[32], p[33], p[34], p[35], p[36],
                 p[37], p[38], p[39], p[40]);
  threads[current_thread].state = ThreadState::finished;
}

static void stopThread(ThreadState state) {
  Thread &thread = threads[current_thread];
  thread.state = state;
  swapcontext(&thread.context, &scheduler);
}

void __syncthreads() { stopThread(ThreadState::waiting); }

static std::mt19937 random_numbers;

void letOtherThreadsRun() {
  if (random_numbers() % 4 == 0)
    stopThread(ThreadState::ready);
}

static size_t countThreads(ThreadState state) {
  return std::count_if(
      threads.begin(), threads.begin() + blockDim.x,
      [state](const Thread &thread) { return thread.state == state; });
}

static void runBlock() {
  const size_t count = blockDim.x;
  if (threads.size() < count)
    threads.resize(count);
  for (size_t i = 0; i < count; ++i) {
    Thread &thread = threads[i];
    if (thread.stack.empty()) {
      thread.stack.resize(1 << 18);
#ifdef VALGRIND_STACK_REGISTER
      // Otherwise Memcheck takes the change to another stack for a large frame.
      VALGRIND_STACK_REGISTER(thread.stack.data(),
                              thread.stack.data() + thread.stack.size());
#endif
    }
    getcontext(&thread.context);
    thread.context.uc_stack.ss_sp = thread.stack.data();
    thread.context.uc_stack.ss_size = thread.stack.size();
    thread.context.uc_link = &scheduler;
    makecontext(&thread.context, runThread, 0);
    thread.state = ThreadState::ready;
  }
  std::vector<size_t> order(count);
  std::iota(order.begin(), order.end(), 0);
  while (countThreads(ThreadState::finished) < count) {
    std::shuffle(order.begin(), order.end(), random_numbers);
    for (size_t i : order) {
      if (threads[i].state != ThreadState::ready)
        continue;
      current_thread = i;
      threadIdx = {static_cast<int>(i), 0, 0};
      swapcontext(&scheduler, &threads[i].context);
    }
    if (countThreads(ThreadState::ready) != 0)
      continue;
    // The threads that aren't finished are at a barrier.
    if (countThreads(ThreadState::waiting) == count)
      for (size_t i : order)
        threads[i].state = ThreadState::ready;
    else if (countThreads(ThreadState::finished) != count)
      fail("not all threads of a block reach a barrier");
  }
}

struct KernelArguments {
  int32_t version;
  int32_t count;
  void **bases;
  void **addresses;
  int64_t *sizes;
  int64_t *types;
  void **names;
  void **mappers;
  int64_t tripcount;
  int64_t flags;
  int32_t teams[3];
  int32_t threads[3];
  int32_t shared_memory;
};

static Kernel findKernel(const void *id) {
  Dl_info info;
  if (dladdr(id, &info) == 0 || info.dli_sname == nullptr)
    fail("unknown kernel");
  std::string name = info.dli_sname;
  const size_t suffix = name.rfind("id__");
  if (suffix == std::string::npos)
    fail("unexpected name " + name);
  name.replace(suffix, 4, "kernel__");
  void *kernel = dlsym(RTLD_DEFAULT, name.c_str());
  if (kernel == nullptr)
    fail("no kernel " + name);
  return reinterpret_cast<Kernel>(kernel);
}

extern "C" {

char rex_target_kernel_ident[64];

void rex_offload_init(void) {}
void rex_offload_fini(void) {}

int omp_get_num_devices(void) { return 1; }

void *omp_get_mapped_ptr(const void *address, int) {
  return findDeviceAddress(address);
}

int omp_target_memcpy(void *destination, const void *source, size_t size,
                      size_t destination_offset, size_t source_offset, int,
                      int) {
  memcpy(static_cast<char *>(destination) + destination_offset,
         static_cast<const char *>(source) + source_offset, size);
  return 0;
}

void __tgt_target_data_begin(int64_t, int32_t count, void **bases,
                             void **addresses, int64_t *sizes, int64_t *types) {
  beginData({count, bases, addresses, sizes, types});
}

void __tgt_target_data_end(int64_t, int32_t count, void **bases,
                           void **addresses, int64_t *sizes, int64_t *types) {
  endData({count, bases, addresses, sizes, types});
}

void __tgt_target_data_update(int64_t, int32_t count, void **, void **addresses,
                              int64_t *sizes, int64_t *types) {
  for (int i = 0; i < count; ++i) {
    char *host = static_cast<char *>(addresses[i]);
    char *device = findDeviceAddress(host, sizes[i]);
    if (device == nullptr)
      continue;
    if (types[i] & TO)
      memcpy(device, host, sizes[i]);
    if (types[i] & FROM)
      copyToHost(host, device, sizes[i]);
  }
}

int __tgt_target_kernel(void *, int64_t, int32_t team_count,
                        int32_t thread_count, void *id,
                        KernelArguments *launch) {
  if (team_count < 1 || thread_count < 1 || thread_count > 1024 ||
      launch->teams[0] != team_count || launch->threads[0] != thread_count)
    fail("wrong size of a kernel launch");
  const Arguments arguments = {launch->count, launch->bases, launch->addresses,
                               launch->sizes, launch->types};
  current_kernel = findKernel(id);
  beginData(arguments);
  int parameter = 0;
  for (int i = 0; i < arguments.count; ++i) {
    const int64_t type = arguments.types[i];
    if (!(type & TARGET_PARAM))
      continue;
    if (++parameter > kMaxParameters)
      fail("too many kernel arguments");
    char *base = static_cast<char *>(arguments.bases[i]);
    if (type & LITERAL) {
      parameters[parameter] = base;
      continue;
    }
    char *address = static_cast<char *>(arguments.addresses[i]);
    char *device =
        findDeviceAddress(address, arguments.sizes[i], type & IMPLICIT);
    parameters[parameter] =
        device != nullptr ? device - (address - base) : base;
  }
  gridDim = {team_count, 1, 1};
  blockDim = {thread_count, 1, 1};
  for (int block = 0; block < team_count; ++block) {
    blockIdx = {block, 0, 0};
    runBlock();
  }
  endData(arguments);
  return 0;
}

} // extern "C"
