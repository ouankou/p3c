/* The type of the loop's index is a member typedef of a class template. */
#include <cstddef>
#include <cstdio>
#include <vector>

template <typename T> class numbers {
public:
  typedef std::size_t size_type;
  typedef T value_type;
  explicit numbers(size_type count) : data(count) {
#pragma omp parallel for num_threads(2)
    for (size_type i = 0; i < data.size(); i++)
      data[i] = static_cast<value_type>(i + 1);
  }

  T sum() const {
    const size_type count = data.size();
    value_type result = T();
#pragma omp parallel for num_threads(2) schedule(dynamic) reduction(+ : result)
    for (size_type i = count; i > 0; --i)
      result += data[i - 1];
    return result;
  }

  T pairs() const {
    typedef typename std::size_t index;
    T result = T();
#pragma omp parallel for collapse(2) num_threads(2) reduction(+ : result)
    for (size_type i = 0; i < data.size(); i += 2)
      for (index j = 0; j < 2; j++)
        result += data[i] * (j + 1);
    return result;
  }

private:
  std::vector<T> data;
};

int main() {
  numbers<int> whole(10);
  numbers<double> real(5);
  std::printf("%d %g\n", whole.sum(), real.sum());
  std::printf("%d %g\n", whole.pairs(), real.pairs());
  return 0;
}
