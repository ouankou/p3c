// The parts of CUDA that generated kernels use, for a C++ compiler of the host.
#pragma once

#define __global__
#define __device__
#define __host__
#define __shared__
#define __launch_bounds__(threads)

struct cuda_dimensions {
  int x, y, z;
};
extern cuda_dimensions gridDim, blockDim, blockIdx, threadIdx;

// All threads of a block wait for each other.
void __syncthreads();

// Other threads of the block can run between the computation of a new value and
// the exchange, which fails then if they changed the object.
void letOtherThreadsRun();
template <typename Object, typename Value>
bool compareExchange(Object *object, Value *expected, Value *desired, bool weak,
                     int success_order, int failure_order) {
  letOtherThreadsRun();
  return __atomic_compare_exchange(object, expected, desired, weak,
                                   success_order, failure_order);
}
#define __atomic_compare_exchange compareExchange

// Kernels and the host use OpenMP functions with the same names.
#define omp_get_num_teams device_omp_get_num_teams
#define omp_get_num_threads device_omp_get_num_threads
#define omp_get_team_num device_omp_get_team_num
#define omp_get_thread_num device_omp_get_thread_num
#define omp_in_parallel device_omp_in_parallel
#define omp_is_initial_device device_omp_is_initial_device
