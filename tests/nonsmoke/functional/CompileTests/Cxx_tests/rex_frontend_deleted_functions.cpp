// Deleted and defaulted functions and function templates, some with attributes

#define HIDDEN __attribute__((visibility("hidden")))

template <class T> int deleted(T) = delete;
template <> int deleted<int>(int i) { return i; }
template <class T> auto trailing(T t) -> decltype(t + 1) = delete;
template <class T> HIDDEN constexpr int hidden(T) = delete;
HIDDEN int hidden(int) = delete;
__attribute__((noreturn)) void stop(int) = delete;
HIDDEN int kept(int i) { return i; }

namespace library {
template <class T> void reference(const T &&) = delete;
template <class T> const T &reference(const T &t) { return t; }
} // namespace library

struct members {
  members() = default;
  template <class T> members(T) = delete;
  template <class T> int get(T) = delete;
  HIDDEN int get(int i) { return i; }
  template <class T> friend int friend_template(T) = delete;
  HIDDEN friend int friend_function(members) = delete;
  template <class T> friend auto friend_trailing(T t) -> int = delete;
};
template <class T> struct templated {
  templated() = default;
  templated(const templated &) = delete;
  int get(T) = delete;
  template <class U> int convert(U) = delete;
};

// Overload resolution must see that these are deleted
template <class T> auto usable(int) -> decltype(deleted(T()), 1) { return 1; }
template <class T> int usable(...) { return 0; }
template <class T>
auto usable_reference(int) -> decltype(library::reference(T()), 1) {
  return 1;
}
template <class T> int usable_reference(...) { return 0; }
template <class T> auto usable_member(T t) -> decltype(members().get(t), 1) {
  return 1;
}
template <class T> int usable_member(...) { return 0; }

int main() {
  int i = 0;
  templated<int> object;
  (void)object;
  int result = deleted(0) + usable<int>(0) - 1 + usable<long>(0);
  result += usable_reference<int>(0) + library::reference(i);
  result += usable_member<int>(1) - 1 + usable_member<long>(1L);
  return result + kept(0);
}
