// Memcheck preloads this library: LLVM's allocators then hand out zeros.
//
// Clang never sets one of the packed flags in its declarations. For sums of 8
// and 16 bits, Memcheck takes every bit above an undefined one for undefined,
// too. So the flags that Clang does set become undefined in every class, and
// so do the sizes and pointers that depend on them. See issue #95.

#include "llvm/Support/MemAlloc.h"

#include <cstring>
#include <new>

void *llvm::allocate_buffer(size_t Size, size_t Alignment) {
  void *buffer = ::operator new(Size, std::align_val_t(Alignment));
  std::memset(buffer, 0, Size);
  return buffer;
}
