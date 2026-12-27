// Functions whose first declaration is in the body of another function.
namespace values {
template <typename T> int early = T().get();
}
struct late;

namespace library {
int stop(int) noexcept;
template <typename T> struct holder {
  T value = stop(1);
};
inline int finish() noexcept {
  int stop() noexcept;
  return stop();
}
int stop() noexcept;
template <typename T> struct other {
  T value = stop() + finish();
};
struct in_member {
  int get() {
    int other_stop();
    return other_stop();
  }
};
int other_stop();
int last_stop(int n) { return n; }
template <typename T> int in_template(T t) {
  if (t) {
    int last_stop(int);
    return last_stop(t);
  }
  return 0;
}
inline void unused() {
  int linked_stop();
  linked_stop();
}
} // namespace library
extern "C++" {
namespace library {
int linked_stop();
}
}

struct late {
  int get() {
    return library::stop() + library::finish() + library::other_stop();
  }
};
int library::stop() noexcept { return 1; }
int library::stop(int) noexcept { return 2; }
int library::other_stop() { return 3; }
int library::linked_stop() { return 6; }
namespace values {
int use = early<late>;
}

int main() {
  int stop();
  int in_library = library::holder<int>().value + library::other<int>().value +
                   library::in_member().get() + library::in_template(4);
  return values::use + in_library + stop() + library::linked_stop() -
         (5 + 2 + 2 + 3 + 4 + 5 + 6);
}
int stop() { return 5; }
