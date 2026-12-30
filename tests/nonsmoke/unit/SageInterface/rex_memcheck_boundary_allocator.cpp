// Reads a number that nobody wrote. It comes from an allocator of LLVM, or
// with an argument from operator new.
#include "llvm/Support/Allocator.h"

#include <cstdio>

int main(int argc, char **) {
  llvm::BumpPtrAllocator allocator;
  int *number = new int;
  if (*(argc > 1 ? number : allocator.Allocate<int>()) != 0)
    std::puts("nonzero");
  delete number;
  return 0;
}
