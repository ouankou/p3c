// A comma-separated declaration can declare the same function more than
// once, and can declare overloads.

namespace N {
int twice(int), twice(int);
int twice(int x) { return x; }
} // namespace N

int overload(int), overload(double), overload(int);
int overload(int x) { return x; }
int overload(double) { return 0; }

extern "C" int linked(int), linked(int);
extern "C" int linked(int x) { return x; }

int main() {
  int local(int), local(int);
  return N::twice(0) + overload(0) + overload(0.0) + linked(0);
}
