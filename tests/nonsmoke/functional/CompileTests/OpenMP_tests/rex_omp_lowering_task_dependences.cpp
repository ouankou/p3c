#include <cstdio>
struct Node {
  int value = 0;
  void link(Node &next) {
#pragma omp task depend(in : value) depend(out : next.value) shared(next)
    next.value = value + 1;
  }
};
int main() {
  Node nodes[30];
  int total = 0;
  int &alias = total;
#pragma omp parallel num_threads(4)
#pragma omp single
  {
    for (int i = 0; i + 1 < 30; ++i)
      nodes[i].link(nodes[i + 1]);
#pragma omp task depend(in : nodes[29].value) depend(inout : alias) shared(total, nodes)
    total += nodes[29].value;
#pragma omp task depend(inout : total) shared(total)
    total *= 2;
  }
  std::printf("%d\n", total);
}
