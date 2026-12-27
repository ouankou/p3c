// Enumerators hide the names around their enum in the rest of its definition

namespace library {
enum class launch;
constexpr launch operator|(launch a, launch b);
enum class launch { async = 1, deferred = 2, any = async | deferred };
constexpr launch operator|(launch a, launch b) {
  return launch(int(a) | int(b));
}
template <class F> int async(launch policy, F f) { return f() + int(policy); }
template <class F> int async(F f) {
  return library::async(launch::async | launch::deferred, f);
}
} // namespace library

enum class scoped { f = 1, g = f, h = f + 1 };
int f() { return 0; }
int g = 4;
enum outer { x = 7, y };

struct members {
  enum class scoped { f = 1, v = f, w = v };
  int f;
  int v;
  enum outer { x = 1, y = x + 1, z = sizeof(char[y]) };
  enum class own { x = 3, y = x + 2 };
  static const int first = x, second = int(own::x), third = int(::x);
};
template <class T> struct dependent {
  enum class own { x = sizeof(T), y = x * 2 };
  enum { v = int(own::y), w = v + 1 };
};
static_assert(members::y == 2 && members::z == 2 && members::first == 1, "");
static_assert(members::second == 3 && members::third == 7, "");
static_assert(int(members::own::y) == 5, "");
static_assert(dependent<short>::w == 5, "");

int local() {
  int f = 2;
  enum class scoped { f = 5, g = f };
  enum { x = 9, y = x };
  return int(scoped::g) + f + y + ::y;
}

int main() {
  int result = library::async([] { return 1; }) - 4;
  result += int(library::launch::any) - 3 + int(scoped::h) - 2;
  result += int(members::scoped::w) - 1 + f() + g - 4;
  return result + local() - 24;
}
