#include "sageAstJsonPrivate.h"

#include <pthread.h>
#include <sys/resource.h>

#include <atomic>
#include <exception>
#include <thread>

namespace Rose {
namespace AstJson {

namespace {

// Hands out the parts of a range to threads, always the first one that is left.
// So all parts in front of a part that fails are processed, too, and the
// reported failure doesn't depend on the threads.
class PartQueue {
public:
  PartQueue(size_t count, size_t part_size, const PartFunction &process)
      : count_(count), part_size_(part_size), process_(process) {}

  void run() noexcept {
    while (!has_failed_) {
      const size_t part = next_++;
      const size_t first = part * part_size_;
      if (first >= count_)
        return;
      try {
        process_(first, std::min(first + part_size_, count_));
      } catch (...) {
        const std::lock_guard<std::mutex> lock(mutex_);
        if (!failure_ || part < failed_part_) {
          failure_ = std::current_exception();
          failed_part_ = part;
        }
        has_failed_ = true;
      }
    }
  }

  void rethrowFailure() const {
    if (failure_)
      std::rethrow_exception(failure_);
  }

private:
  const size_t count_;
  const size_t part_size_;
  const PartFunction &process_;
  std::atomic<size_t> next_{0};
  std::atomic<bool> has_failed_{false};
  std::mutex mutex_;
  std::exception_ptr failure_;
  size_t failed_part_ = 0;
};

// Types and expressions are read and written recursively, so a thread needs the
// same stack as the main thread.
size_t stackSize() {
  constexpr size_t default_size = size_t(64) << 20;
  rlimit limit;
  if (getrlimit(RLIMIT_STACK, &limit) != 0 || limit.rlim_cur == RLIM_INFINITY ||
      limit.rlim_cur < default_size)
    return default_size;
  return limit.rlim_cur;
}

class Threads {
public:
  // The system can refuse a thread.  Then the others do its work.
  Threads(size_t count, PartQueue &queue) {
    pthread_attr_t attributes;
    if (pthread_attr_init(&attributes) != 0)
      return;
    if (pthread_attr_setstacksize(&attributes, stackSize()) == 0) {
      threads_.reserve(count);
      pthread_t thread;
      while (threads_.size() < count &&
             pthread_create(
                 &thread, &attributes,
                 [](void *queue) -> void * {
                   static_cast<PartQueue *>(queue)->run();
                   return nullptr;
                 },
                 &queue) == 0)
        threads_.push_back(thread);
    }
    pthread_attr_destroy(&attributes);
  }
  ~Threads() {
    for (pthread_t thread : threads_)
      pthread_join(thread, nullptr);
  }
  Threads(const Threads &) = delete;
  Threads &operator=(const Threads &) = delete;

private:
  std::vector<pthread_t> threads_;
};

} // namespace

unsigned threadsFor(const Options &options) {
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
  (void)options;
  return 1;
#else
  // More threads hardly help: the nodes themselves are made by one thread.
  constexpr unsigned most_useful = 8;
  return options.threads != 0
             ? options.threads
             : std::clamp(std::thread::hardware_concurrency(), 1u, most_useful);
#endif
}

void processInParts(size_t count, size_t part_size, unsigned threads,
                    const PartFunction &process) {
  ROSE_ASSERT(part_size != 0 && threads != 0);
  const size_t parts = count / part_size + (count % part_size != 0);
  PartQueue queue(count, part_size, process);
  {
    // Also for one thread, so that a violation doesn't depend on their number
    const SgNode::ReadOnlyScope read_only;
    const Threads helpers(
        std::min<size_t>(threads, std::max<size_t>(parts, 1)) - 1, queue);
    queue.run();
  }
  queue.rethrowFailure();
}

} // namespace AstJson
} // namespace Rose
