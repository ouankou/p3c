// A region can stand in a function whose name is not an identifier, and
// __func__ in the region names that function.
#include <cstdio>

struct Object {
  Object() {
#pragma omp parallel num_threads(1)
    std::printf("%s %s\n", __func__, __PRETTY_FUNCTION__);
  }
  ~Object() {
#pragma omp parallel num_threads(1)
    std::printf("%s %s\n", __func__, __PRETTY_FUNCTION__);
  }
  int operator()(int x) const {
#pragma omp parallel num_threads(1)
#pragma omp task shared(x)
    x += std::printf("%s %s %zu\n", __func__, __PRETTY_FUNCTION__,
                     sizeof(__func__));
    return x;
  }
  explicit operator bool() const {
    bool result = false;
#pragma omp parallel num_threads(1) shared(result)
    result = true;
    return result;
  }
};

namespace names {
static int run(const char *name = nullptr) {
#pragma omp parallel for num_threads(1)
  for (int i = 0; i < 1; i++)
    name = __FUNCTION__;
  return std::printf("%s\n", name);
}
} // namespace names

int main() {
  Object object;
  std::printf("%d\n", object(1) + names::run() + (object ? 100 : 0));
  return 0;
}
