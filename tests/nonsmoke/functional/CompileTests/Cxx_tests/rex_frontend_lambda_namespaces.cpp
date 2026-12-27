// Lambda expressions in the later parts of a namespace and in linkage blocks
namespace library {
constexpr int first = 1;
}
namespace library {
auto variable = [](int x) { return x + first; };
auto generic = [](auto x) { return x + first; };
template <class T> auto pattern = [](T x) { return x + first; };
int called = [] { return first; }();
int nested = [] { return [](int x) { return x + first; }(2); }();
struct member {
  int value = [] { return first + 1; }();
  static int function() {
    return [](int x) { return x + first; }(3);
  }
};
template <class T> struct member_of {
  T value = [] { return T(first); }();
};
inline namespace version {
auto deeper = [](int x) { return x + first; };
} // namespace version
} // namespace library
namespace library {
inline namespace version {
auto again = [](int x) { return deeper(x) + variable(x); };
} // namespace version
} // namespace library
namespace {
auto unnamed = [] { return 1; };
} // namespace
namespace {
auto unnamed_again = [] { return unnamed(); };
} // namespace
extern "C++" {
auto in_linkage = [] { return 1; };
namespace library {
auto nested_in_linkage = [](int x) { return x + first; };
} // namespace library
}
extern "C" {
static auto c_linkage = [](auto x) { return x; };
}
extern "C++" auto single_linkage = [] { return 1; };

int main() {
  using namespace library;
  int result = variable(1) - 2 + generic(1L) - 2 + pattern<int>(1) - 2;
  result += called - 1 + nested - 3;
  result += member().value - 2 + member::function() - 4;
  result += member_of<int>().value - 1 + deeper(1) - 2 + again(1) - 4;
  result += in_linkage() - 1 + nested_in_linkage(1) - 2 + c_linkage(0);
  return result + unnamed_again() - 1 + single_linkage() - 1;
}
