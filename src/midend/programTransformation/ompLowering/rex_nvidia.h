#include <stdint.h>

extern __device__ void
XOMP_static_sched_init(int lb, int up, int step, int orig_chunk_size,
                       int _p_num_threads, int _p_thread_id,
                       int *loop_chunk_size, int *loop_sched_index,
                       int *loop_stride);
extern __device__ int
XOMP_static_sched_next(int *loop_sched_index, int loop_end, int orig_step,
                       int loop_stride, int loop_chunk_size, int _p_num_threads,
                       int _p_thread_id, int *lb, int *ub);
extern __device__ int getCUDABlockThreadCount(int dimension_no);
extern __device__ int getLoopIndexFromCUDAVariables(int dimension_no);

// Reduce the values of the threads of a block, and store the result of the
// block in the element for it. The operations are the XOMP_REDUCTION_* values.
#define XOMP_INNER_BLOCK_REDUCTION_DECL(name, dtype)                           \
  extern __device__ void xomp_inner_block_reduction_##name(                    \
      dtype local_value, dtype *grid_level_results, int reduction_op);

XOMP_INNER_BLOCK_REDUCTION_DECL(bool, bool)
XOMP_INNER_BLOCK_REDUCTION_DECL(char, char)
XOMP_INNER_BLOCK_REDUCTION_DECL(schar, signed char)
XOMP_INNER_BLOCK_REDUCTION_DECL(uchar, unsigned char)
XOMP_INNER_BLOCK_REDUCTION_DECL(short, short)
XOMP_INNER_BLOCK_REDUCTION_DECL(ushort, unsigned short)
XOMP_INNER_BLOCK_REDUCTION_DECL(int, int)
XOMP_INNER_BLOCK_REDUCTION_DECL(uint, unsigned int)
XOMP_INNER_BLOCK_REDUCTION_DECL(long, long)
XOMP_INNER_BLOCK_REDUCTION_DECL(ulong, unsigned long)
XOMP_INNER_BLOCK_REDUCTION_DECL(longlong, long long)
XOMP_INNER_BLOCK_REDUCTION_DECL(ulonglong, unsigned long long)
XOMP_INNER_BLOCK_REDUCTION_DECL(float, float)
XOMP_INNER_BLOCK_REDUCTION_DECL(double, double)

#undef XOMP_INNER_BLOCK_REDUCTION_DECL

// The OpenMP functions for the code in kernels. A team is a block, and target
// regions without a parallel construct have one thread in each block.
extern "C" {
inline __device__ int omp_is_initial_device(void) { return 0; }
inline __device__ int omp_get_num_teams(void) { return gridDim.x; }
inline __device__ int omp_get_team_num(void) { return blockIdx.x; }
inline __device__ int omp_get_num_threads(void) { return blockDim.x; }
inline __device__ int omp_get_thread_num(void) { return threadIdx.x; }
inline __device__ int omp_in_parallel(void) { return blockDim.x > 1; }
}

struct DeviceEnvironmentTy {
  uint32_t DebugKind;
  uint32_t NumDevices;
  uint32_t DeviceNum;
  uint32_t DynamicMemSize;
};
