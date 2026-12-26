// Clause expressions whose types are spelled in different ways.
#include <omp.h>
#include <stdio.h>

template <typename T> struct buffer {
  T *data;
  int size;
};
struct plain {
  int size;
};
typedef buffer<int> ints;
typedef int *vector;
typedef vector vectors[2];
namespace n {
template <typename T> using buffers = buffer<T>[2];
}

int members() {
  buffer<int> array[2] = {{nullptr, 2}, {nullptr, 3}};
  buffer<double> single = {nullptr, 2};
  buffer<double> *pointer = &single;
  buffer<double> &reference = single;
  ints named[2] = {{nullptr, 1}, {nullptr, 4}};
  n::buffers<long> alias = {{nullptr, 3}, {nullptr, 2}};
  const plain fixed[1] = {{2}};
  decltype(single) copy = {nullptr, 3};
  int sum = 0;
#pragma omp parallel num_threads(array[1].size) reduction(+ : sum)
  sum += omp_get_num_threads() == 3;
#pragma omp parallel num_threads(pointer->size) reduction(+ : sum)
  sum += omp_get_num_threads() == 2;
#pragma omp parallel num_threads(reference.size) reduction(+ : sum)
  sum += omp_get_num_threads() == 2;
#pragma omp parallel num_threads(named[1].size) reduction(+ : sum)
  sum += omp_get_num_threads() == 4;
#pragma omp parallel num_threads((alias + 1)->size) reduction(+ : sum)
  sum += omp_get_num_threads() == 2;
#pragma omp parallel num_threads(fixed[0].size) reduction(+ : sum)
  sum += omp_get_num_threads() == 2;
#pragma omp parallel num_threads(copy.size) reduction(+ : sum)
  sum += omp_get_num_threads() == 3;
  return sum;
}

int elements() {
  int values[4] = {1, 2, 3, 4}, sum = 0;
  vector pointer = values;
  vectors pointers = {values, values + 2};
  vector &reference = pointer;
  buffer<int> owner[1] = {{values, 4}};
#pragma omp parallel num_threads(4)
#pragma omp single
  {
#pragma omp task depend(out : pointer[0 : 2]) shared(values)
    values[0] = 10;
#pragma omp taskwait
#pragma omp task depend(inout : pointer[0 : 2]) shared(values)
    values[0] *= 2;
#pragma omp taskwait
#pragma omp task depend(in : reference[0 : 2]) depend(out : pointers[1][1])    \
    shared(values)
    values[3] = values[0] + 1;
#pragma omp taskwait
#pragma omp task depend(in : owner[0].data[3]) shared(values, sum)
    sum = values[3];
  }
#pragma omp parallel for num_threads(*pointers[1]) reduction(+ : sum)
  for (int i = 0; i < 4; i++)
    sum += values[i];
  return sum;
}

int main() {
  omp_set_dynamic(0);
  printf("%d %d\n", members(), elements());
  return 0;
}
