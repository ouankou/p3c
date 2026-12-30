# OpenMP Lowering CPU Equivalence Tests

This suite validates CPU lowering semantics by comparing:

1. Original OpenMP source compiled and executed with LLVM OpenMP runtime (`libiomp5`)
2. REX-lowered source (`rose_*.c` + optional `rex_lib_*.c`) compiled and executed with the same runtime

For each test case, the harness runs both binaries repeatedly with `OMP_NUM_THREADS=2` and `OMP_NUM_THREADS=4`.

Comparison modes:

- `exact`: strict stdout/stderr match
- `silent`: the lowered program checks its results and prints only errors, for programs that Clang's version can't run reliably
- `sort`: preserves first line and sorts the remaining stdout lines (used for expected print interleaving differences)

## Device regions

A program with `target` regions also has a file with CUDA kernels, `rex_lib_*.cu`. The harness needs neither a CUDA compiler nor a GPU for it:

- `device/cuda_host.h` defines the CUDA keywords and functions that the kernels use, so that the C++ compiler can build them for the host.
- `device/offload_runtime.cpp` implements the functions of the offloading runtime that the lowered program calls. The device has its own memory, so data that the program does not map is missing in the kernel. The threads of a block run in random order between barriers. They can also change at an atomic exchange, so atomic updates have to repeat.

Wrong use of the runtime (an unmapped pointer, an access outside of the mapped data, a missing kernel) ends the program with a message and exit code 70.

This checks what the kernels compute. It does not check that the CUDA compiler accepts them.

The suite intentionally stages only `omp.h` from LLVM into a local include directory so the compiler still resolves its native C standard headers.
