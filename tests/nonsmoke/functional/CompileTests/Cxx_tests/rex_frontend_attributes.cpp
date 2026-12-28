// Attributes are written where the source has them.  Many change what a program
// does, so this program returns another number if one is lost.

typedef __SIZE_TYPE__ size_type;

namespace [[deprecated("use p3c")]] old_name {
int value = 1;
}
namespace also_old __attribute__((deprecated)) {
int value = 2;
}

// Classes
struct [[nodiscard("a result")]] result {
  int value;
};
class [[gnu::packed]] packed_before {
public:
  char tag;
  int value;
};
struct packed_after {
  char tag;
  int value;
} __attribute__((packed));
template <class T> struct [[gnu::packed]] packed_template {
  char tag;
  T value;
};
template <> struct __attribute__((packed)) packed_template<short> {
  char tag;
  short value;
  int more;
};
template <class T> struct alignas(16) packed_template<T *> {
  T *value;
};
template <> struct alignas(32) packed_template<char> {
  char value;
};
enum class [[nodiscard]] status { good [[maybe_unused]] = 3, bad };
enum [[gnu::packed]] small { small_zero, small_one };

// Where the address of an argument differs, the caller copied the object.
struct [[clang::trivial_abi]] handle {
  int *owner;
  explicit handle(int *pointer) : owner(pointer) {}
  handle(const handle &other) : owner(other.owner) { *owner += 10; }
  ~handle() { *owner += 1; }
};
int take(handle value) { return *value.owner; }

// The order of construction
struct ordered {
  static int next;
  int position;
  ordered() : position(++next) {}
};
int ordered::next = 0;
ordered second __attribute__((init_priority(300)));
[[gnu::init_priority(200)]] ordered first;

// Functions
[[nodiscard]] int plain_function() { return 1; }
[[gnu::noinline, gnu::cold]] int two_attributes(int value) { return value; }
int behind_name [[gnu::noinline]] (int value) { return value + 1; }
[[gnu::visibility("hidden")]] int hidden_function() { return 8; }
[[using gnu: cold, noinline]] int common_scope() { return 9; }
extern "C" [[gnu::weak]] int linked();
extern "C" int another_name(int value) { return value * 2; }
extern "C" int aliased(int value) __attribute__((alias("another_name")));
template <class T> [[nodiscard("a copy")]] T copy(T value) { return value; }
template <class T> __attribute__((noinline)) T slow_copy(T value);
template <class T> T slow_copy(T value) { return value; }
[[noreturn]] void leave();
__attribute__((noreturn)) void leave_twice() {
  auto once = [](int) __attribute__((noreturn)) { __builtin_abort(); };
  once(1);
}
template <class T> __attribute__((noreturn)) void leave_template(T value) {
  __builtin_abort();
}
constexpr int
enabled(int value) __attribute__((enable_if(value > 10, "a large constant"))) {
  return 1;
}
constexpr int enabled(...) { return 2; }

struct base {
  virtual ~base() {}
  virtual int run() __attribute__((noinline)) = 0;
  [[nodiscard]] virtual int number() const { return 1; }
};
struct derived final : base {
  int run() override __attribute__((noinline));
  [[nodiscard("number")]] int number() const override { return 2; }
  [[deprecated]] explicit derived(double) {}
  [[gnu::always_inline]] derived() {}
  static int counter;
  int field __attribute__((annotate("a field", 1, "two"))) = 4;
  [[deprecated]] int old_field = 5;
  __attribute__((noreturn)) void leave_member() const { __builtin_abort(); }
  __attribute__((nonnull(1 + 1))) int read(const int *value) { return *value; }
  __attribute__((noinline)) friend int look(const derived &value) {
    return value.field;
  }
  template <class T> [[gnu::noinline]] int member_template(T value) const {
    return static_cast<int>(value);
  }
  int operator()(int value) const __attribute__((pure)) { return value; }
};
int derived::counter [[gnu::used]] = 6;
__attribute__((noinline)) int derived::run() { return 3; }

// Aliases and variables
using packed_pointer [[maybe_unused]] = packed_after *;
using aligned_integer __attribute__((aligned(16))) = int;
typedef int old_integer [[deprecated]];
template <class T> using old_alias [[deprecated]] = T;
template <class T> [[deprecated]] constexpr T old_constant = T(3);
template <class T> alignas(64) T aligned_variable = T(8);
[[maybe_unused]] static int unused_number = 1;
thread_local int per_thread __attribute__((tls_model("initial-exec"))) = 7;
[[gnu::section("p3c_numbers"), gnu::used]] int in_section = 5;
template <typename T> struct linked_member {
  static int count;
};
extern "C++" template <> [[gnu::aligned(64)]] int linked_member<int>::count = 8;
extern int __start_p3c_numbers[];
extern int __stop_p3c_numbers[];

int parameters([[maybe_unused]] int first, int second [[maybe_unused]],
               int third __attribute__((unused)), int fourth = 4) {
  return fourth;
}

// Everything in a template, which Clang copies for each instance
template <class T>
int in_function([[maybe_unused]] T first, int second [[maybe_unused]]) {
  [[maybe_unused]] T local = first;
  struct [[gnu::packed]] inner {
    char tag [[maybe_unused]];
    int value;
  };
  auto lambda = [](auto value, [[maybe_unused]] int other)
      __attribute__((noinline)) { return value; };
  return lambda(static_cast<int>(sizeof(inner)), 1);
}
template <class T> struct in_class {
  [[nodiscard]] int member([[maybe_unused]] T value) { return 1; }
  template <class U> [[nodiscard]] int twice(U value [[gnu::unused]]) {
    return 2;
  }
  template <class U> struct [[gnu::packed]] nested {
    char tag;
    [[maybe_unused]] U value;
  };
  template <class U> using alias [[deprecated]] = U;
  __attribute__((noinline)) friend int look_into(in_class) { return 4; }
  enum kind { zero [[deprecated]], one };
  [[deprecated]] typedef int old_type;
};
template <> [[gnu::noinline]] int in_class<char>::member([[gnu::unused]] char) {
  return 7;
}
template struct in_class<short>;
template __attribute__((noinline)) int in_function<long>(long, int);

int main() {
  int failures = 0;
  failures += sizeof(packed_before) != 5;
  failures += sizeof(packed_after) != 5;
  failures += sizeof(packed_template<long>) != 1 + sizeof(long);
  failures += sizeof(packed_template<short>) != 7;
  failures += sizeof(packed_template<int *>) != 16;
  failures += sizeof(packed_template<char>) != 32;
  failures += sizeof(small) != 1;
  int copies = 0;
  handle owner(&copies);
  take(owner);
  failures += copies != 11;
  failures += first.position != 1;
  failures += second.position != 2;
  failures += plain_function() + two_attributes(2) + behind_name(3) != 7;
  failures += hidden_function() + common_scope() != 17;
  failures += linked != nullptr;
  failures += aliased(4) != 8;
  failures += copy(5) + slow_copy(6) != 11;
  failures += enabled(11) != 1 || enabled(9) != 2;
  derived object;
  base &reference = object;
  failures += reference.run() != 3 || reference.number() != 2;
  failures += look(object) != 4 || object.member_template(5.5) != 5;
  failures += object(9) != 9 || derived::counter != 6;
  failures += alignof(aligned_integer) != 16;
  failures += reinterpret_cast<size_type>(&aligned_variable<char>) % 64 != 0;
  failures += per_thread != 7;
  failures += reinterpret_cast<size_type>(&linked_member<int>::count) % 64 != 0;
  failures += linked_member<int>::count != 8;
  failures += *__start_p3c_numbers != 5;
  failures += __stop_p3c_numbers - __start_p3c_numbers != 1;
  failures += parameters(1, 2, 3) != 4;
  auto lambda = [](int value) __attribute__((noinline)) { return value + 1; };
  auto older = [&]([[maybe_unused]] int value) mutable { return failures; };
  auto generic = [](auto value, [[maybe_unused]] int other)
                     __attribute__((noinline)) { return value; };
  failures += lambda(1) != 2 || older(1) != failures || generic(3, 4) != 3;
  in_class<int> object_of_int;
  failures += in_function(1, 2) != 5 || object_of_int.member(1) != 1;
  failures += object_of_int.twice(1) != 2 || look_into(object_of_int) != 4;
  failures += in_class<char>().member('a') != 7;
  failures += sizeof(in_class<int>::nested<int>) != 5;
  [[maybe_unused]] int local = 1, another = 2;
  return failures;
}
