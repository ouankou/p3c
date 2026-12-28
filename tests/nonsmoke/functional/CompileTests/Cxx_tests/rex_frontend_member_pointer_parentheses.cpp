// A pointer to a member needs parentheses if its class is written with a
// leading `::` behind a name.
namespace n {
struct in {
  int v;
};
} // namespace n

struct out {
  n::in part;
  int count;
  n::in other;
  n::in rows[2];
  n::in get() { return part; }
};

n::in(::out::*first) = &out::part;
n::in(::out::*const constant) = &out::other;
const n::in(::out::*to_constant) = &out::part;
int(out::*without_need) = &out::count;
int out::*without = &out::count;
n::in(::out::*(*pointer)) = &first;
n::in(::out::*&reference) = first;
n::in(::out::*array[2]) = {&out::part, &out::other};
n::in (::out::*rows)[2] = &out::rows;
n::in (::out::*method)() = &out::get;

typedef n::in(::out::*alias);
typedef n::in out::*plain_alias;
typedef int out::*integer_alias, (out::*parenthesized_alias);
using other_alias = n::in(::out::*);

struct holder {
  n::in(::out::*member);
  static n::in(::out::*shared);
  operator plain_alias() { return member; }
};
n::in(::out::*holder::shared) = &out::other;

int read(out &object, n::in(::out::*member)) { return (object.*member).v; }
int readUnnamed(out &object, n::in(::out::*));
int readUnnamed(out &object, n::in(::out::*member)) {
  return (object.*member).v;
}

n::in(::out::*choose(bool is_first)) {
  return is_first ? &out::part : &out::other;
}

template <typename T> struct box {
  T value;
  n::in part;
  T(::box<T>::*member);
  n::in(::box<T>::*fixed);
};

template <typename T> T get(out &object, T(::out::*member)) {
  T(::out::*copy) = member;
  return object.*copy;
}

template <typename T> struct size {
  static const int value = sizeof(T);
};

int main() {
  out object = {{1}, 2, {3}, {{4}, {5}}};
  n::in(::out::*local) = first, (::out::*second) = constant;
  int failures = (object.*local).v != 1 || (object.*second).v != 3;
  failures += (object.*to_constant).v != 1 || object.*without_need != 2 ||
              object.*without != 2;
  failures += (object.**pointer).v != 1 || (object.*reference).v != 1;
  failures += (object.*array[1]).v != 3 || (object.*rows)[1].v != 5;
  failures += (object.*method)().v != 1;
  alias named = first;
  other_alias other = named;
  integer_alias integer = &out::count;
  parenthesized_alias parenthesized = integer;
  failures += (object.*other).v != 1 || object.*parenthesized != 2;
  holder held = {&out::other};
  plain_alias converted = held;
  failures += (object.*converted).v != 3 || (object.*holder::shared).v != 3;
  failures += read(object, first) != 1 || readUnnamed(object, second) != 3;
  failures += (object.*choose(true)).v != 1 || (object.*choose(false)).v != 3;
  box<int> number = {6, {7}, &box<int>::value, &box<int>::part};
  failures += number.*number.member != 6 || (number.*number.fixed).v != 7;
  failures += get(object, first).v != 1 || get<int>(object, without) != 2;
  failures += size<n::in(::out::*)>::value != sizeof(n::in(::out::*));
  failures += (object.*static_cast<n::in(::out::*)>(first)).v != 1;
  failures += (object.*(n::in(::out::*))second).v != 3;
  auto *made = new (n::in(::out::*))(first);
  auto *plain = new int out::*(without);
  failures += (object.**made).v != 1 || object.**plain != 2;
  auto lambda = [&object](n::in(::out::*member)) { return (object.*member).v; };
  failures += lambda(second) != 3;
  delete made;
  delete plain;
  return failures;
}
