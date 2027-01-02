// The block declares a variable of the namespace.  In the outlined function,
// which is outside of it, the declaration would name another one.
namespace lib {
int run(int n) {
#pragma rose_outline
  {
    extern int count;
    n += count;
  }
  return n;
}
int count = 3;
} // namespace lib

int main() { return lib::run(1) - 4; }
