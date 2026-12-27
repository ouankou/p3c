// Outside of the block, f(1.5) would call the other function.
namespace space {
int f(double);
int region() {
  int f(int);
  int sum = 0;
#pragma omp parallel reduction(+ : sum)
  sum += f(1.5);
  return sum;
}
} // namespace space
